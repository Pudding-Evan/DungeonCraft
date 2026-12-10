#include "Services/Entities/DungeonEdgeSnap.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "StaticMeshResources.h"

static void DungeonEdgeSnap_AddBoxFaces(const FBox& Box, TArray<FDungeonSnapFace>& Faces)
{
    if (!Box.IsValid) { return; }
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        for (int32 Side = 0; Side < 2; ++Side)
        {
            FBox Face = Box;
            Face.Min[Axis] = Face.Max[Axis] = Side ? Box.Max[Axis] : Box.Min[Axis];
            Faces.Add({Face, Axis});
        }
    }
}

static bool DungeonEdgeSnap_GatherMeshFaces(const UStaticMeshComponent& Component, TArray<FDungeonSnapFace>& Faces)
{
    const UStaticMesh* Mesh = Component.GetStaticMesh();
    if (!Mesh || Mesh->IsCompiling()) { return false; }
    const FStaticMeshRenderData* Data = Mesh->GetRenderData();
    if (!Data || Data->LODResources.IsEmpty()) { return false; }
    const FStaticMeshLODResources& LOD = Data->LODResources[0];
    const auto& Positions = LOD.VertexBuffers.PositionVertexBuffer;
    if (!Positions.GetNumVertices() || !LOD.IndexBuffer.GetNumIndices()) { return false; }

    const int32 FirstFace = Faces.Num();
    // Triangles on the same plane share a coordinate. Keep separate areas apart so an
    // L-shaped mesh does not get a fake face across its empty corner.
    TMap<FIntPoint, TArray<int32>> Planes;
    const FTransform Transform = Component.GetComponentTransform();
    const FBox MeshBounds = Component.Bounds.GetBox();
    for (int32 Index = 0; Index + 2 < LOD.IndexBuffer.GetNumIndices(); Index += 3)
    {
        const FVector A = Transform.TransformPosition(FVector(Positions.VertexPosition(LOD.IndexBuffer.GetIndex(Index))));
        const FVector B = Transform.TransformPosition(FVector(Positions.VertexPosition(LOD.IndexBuffer.GetIndex(Index + 1))));
        const FVector C = Transform.TransformPosition(FVector(Positions.VertexPosition(LOD.IndexBuffer.GetIndex(Index + 2))));
        const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            if (FMath::Abs(Normal[Axis]) < 0.99999) { continue; }
            FBox Face(ForceInit);
            Face += A; Face += B; Face += C;
            const double Plane = (A[Axis] + B[Axis] + C[Axis]) / 3;
            // Do not snap to a brick face set 6 mm inside the actual
            // module end. Keep the outer plane when a bevel or detail is
            // within 1 cm of it. Keep inner corner faces that are farther away.
            const double EndDistance = FMath::Min(FMath::Abs(Plane - MeshBounds.Min[Axis]), FMath::Abs(Plane - MeshBounds.Max[Axis]));
            if (EndDistance > 0.01 && EndDistance < 1.0) { continue; }
            Face.Min[Axis] = Face.Max[Axis] = Plane;
            TArray<int32>& Patches = Planes.FindOrAdd(FIntPoint(Axis, FMath::RoundToInt(Plane * 100)));
            bool bMerged = false;
            for (int32 Patch : Patches)
            {
                // Merge faces only when they form a rectangle, including a quad's two triangles.
                const FBox& Existing = Faces[Patch].Bounds;
                const int32 U = (Axis + 1) % 3, V = (Axis + 2) % 3;
                const bool bSameU = FMath::IsNearlyEqual(Existing.Min[U], Face.Min[U], 0.01)
                    && FMath::IsNearlyEqual(Existing.Max[U], Face.Max[U], 0.01);
                const bool bSameV = FMath::IsNearlyEqual(Existing.Min[V], Face.Min[V], 0.01)
                    && FMath::IsNearlyEqual(Existing.Max[V], Face.Max[V], 0.01);
                if ((bSameU || bSameV) && Existing.ExpandBy(0.01).Intersect(Face))
                {
                    Faces[Patch].Bounds += Face;
                    bMerged = true;
                    break;
                }
            }
            if (!bMerged) { Patches.Add(Faces.Add({Face, Axis})); }
            break;
        }
    }
    return Faces.Num() > FirstFace;
}

void FDungeonEdgeSnap::GatherFaces(AActor* Actor, TArray<FDungeonSnapFace>& OutFaces)
{
    if (!Actor) { return; }
    TInlineComponentArray<UPrimitiveComponent*> Primitives;
    Actor->GetComponents(Primitives, true);
    for (const UPrimitiveComponent* Primitive : Primitives)
    {
        if (!Primitive->IsRegistered() || !Primitive->IsVisible()) { continue; }
        const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Primitive);
        if (!Static || !DungeonEdgeSnap_GatherMeshFaces(*Static, OutFaces))
        {
            DungeonEdgeSnap_AddBoxFaces(Primitive->Bounds.GetBox(), OutFaces);
        }
    }
}

FVector FDungeonEdgeSnap::Snap(const TArray<FDungeonSnapFace>& Moving, const TArray<FDungeonSnapFace>& Targets,
    const FVector& Translation, uint8 AxisMask, double Distance, TArray<FDungeonSnapGuide>& OutGuides)
{
    OutGuides.Reset();
    FVector Result = Translation;
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        if (!(AxisMask & (1 << Axis))) { continue; }
        double BestDistance = Distance;
        double BestDelta = 0;
        TOptional<FDungeonSnapGuide> Guide;
        for (const FDungeonSnapFace& Source : Moving)
        {
            if (Source.Axis != Axis || !Source.Bounds.IsValid) { continue; }
            const FBox Moved = Source.Bounds.ShiftBy(Result);
            for (const FDungeonSnapFace& Target : Targets)
            {
                if (Target.Axis != Axis || !Target.Bounds.IsValid) { continue; }
                const double Delta = Target.Bounds.Min[Axis] - Moved.Min[Axis];
                if (FMath::Abs(Delta) > BestDistance) { continue; }
                FVector Contact = Moved.GetCenter();
                bool bNear = true;
                for (int32 Other = 0; Other < 3; ++Other)
                {
                    if (Other == Axis) { continue; }
                    const double Min = FMath::Max(Moved.Min[Other], Target.Bounds.Min[Other]);
                    const double Max = FMath::Min(Moved.Max[Other], Target.Bounds.Max[Other]);
                    // A plane drag may close a small gap on its other moving axis.
                    const double Tolerance = (AxisMask & (1 << Other)) ? Distance : 0.1;
                    if (Min > Max + Tolerance) { bNear = false; break; }
                    Contact[Other] = (Min + Max) * 0.5;
                }
                if (!bNear) { continue; }
                BestDistance = FMath::Abs(Delta);
                BestDelta = Delta;
                FVector Destination = Contact;
                Destination[Axis] += Delta;
                Guide = FDungeonSnapGuide{Contact, Destination, Axis};
            }
        }
        if (Guide.IsSet())
        {
            Result[Axis] += BestDelta;
            OutGuides.Add(Guide.GetValue());
        }
    }
    return Result;
}
