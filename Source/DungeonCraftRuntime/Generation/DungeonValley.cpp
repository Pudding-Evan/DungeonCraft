#include "Generation/DungeonValley.h"

#include "DynamicMesh/MeshNormals.h"
#include "Element/DungeonElement.h"
#include "Generation/DungeonLayout.h"
#include "Math/RandomStream.h"

struct FDungeonValleyRockStrip
{
    TSet<FIntPoint> Cells;
    double TopZ{0.0};
    bool bRoom{false};
};

static FDungeonValleyRockStrip DungeonValleyCollectRock(const FDungeonLayoutInstance& Instance, bool bRoom)
{
    FDungeonValleyRockStrip Strip;
    Strip.bRoom = bRoom;
    const FTransform World = Instance.GetTransform();
    double Underside = DBL_MAX;
    for (const FDungeonElementPlacement& Part : Instance.Data.Placements)
    {
        const FGameplayTag Tag = Part.GetTypeTag();
        if (!Tag.MatchesTag(DungeonCraftTag_ElementFloor) && (bRoom || !Tag.MatchesTag(DungeonCraftTag_ElementSupport))) { continue; }
        if (!Part.Element || !Part.Element->LocalBounds.IsValid) { continue; }
        const FBox Box = Part.Element->LocalBounds.TransformBy(Part.LocalTransform * World);
        Underside = FMath::Min(Underside, Box.Min.Z);
    }
    Strip.TopZ = Underside == DBL_MAX ? World.GetLocation().Z - 3.0 : Underside;
    const FDungeonCellSet Footprint = bRoom ? Instance.Data.Grid.GetOccupiedCells() : Instance.Data.Grid.WalkCells;
    for (FIntPoint Cell : Footprint.Positions)
    {
        // Mesh tiles use the bottom-left corner of each dungeon cell.
        Strip.Cells.Add(Instance.GridTransform.TransformCell(Cell) - FIntPoint(0, 1));
    }
    return Strip;
}

struct FDungeonValleyRockCorner
{
    UE::Geometry::FIndex2i Caps;
    FVector Shoulder;
};

static void DungeonValleyAppendFlatQuad(UE::Geometry::FDynamicMesh3& Mesh, FVector A, FVector B, FVector C, FVector D)
{
    // Keep the surface normal separate from the neighboring faces.
    const int32 First = Mesh.AppendVertex(A);
    const int32 Second = Mesh.AppendVertex(B);
    const int32 Third = Mesh.AppendVertex(C);
    const int32 Fourth = Mesh.AppendVertex(D);
    Mesh.AppendTriangle(First, Second, Third);
    Mesh.AppendTriangle(First, Third, Fourth);
}

static void DungeonValleyBuildRock(FDungeonValley& Valley, const FDungeonValleyRockStrip& Strip,
    int32 CellSize, FVector2D Offset, double RoomBottom)
{
    auto& Mesh = Valley.Mesh;
    const double Depth = Strip.bRoom ? Strip.TopZ - RoomBottom : 155.0;
    const FIntPoint Quad[]{{0,0}, {0,1}, {1,1}, {1,0}};
    const FIntPoint Neighbors[]{{-1,0}, {0,1}, {1,0}, {0,-1}};
    TMap<FIntPoint, FDungeonValleyRockCorner> Corners;
    const auto Corner = [&](FIntPoint P)
    {
        if (const FDungeonValleyRockCorner* Found = Corners.Find(P)) { return *Found; }
        const FVector2D XY = FVector2D(P) * CellSize;
        FVector2D Inward = FVector2D::ZeroVector;
        for (int32 Y = -1; Y <= 0; ++Y)
        {
            for (int32 X = -1; X <= 0; ++X)
            {
                if (Strip.Cells.Contains(P + FIntPoint(X, Y)))
                {
                    Inward += FVector2D(X + 0.5, Y + 0.5);
                }
            }
        }
        Inward.Normalize();
        const double Grain = FMath::PerlinNoise2D(XY * (Strip.bRoom ? 0.006 : 0.0021) + Offset);

        // Keep the support height and cut back only the room perimeter.
        const FVector2D TopXY = Strip.bRoom ? XY + Inward * (CellSize * (0.18 + 0.08 * Grain)) : XY;
        const FVector2D BottomXY = Strip.bRoom ? XY : XY + Inward * (CellSize * (0.16 + 0.09 * Grain));
        const double ShoulderZ = Strip.TopZ - CellSize * (0.31 + 0.17 * Grain);
        const FDungeonValleyRockCorner RockCorner{
            {Mesh.AppendVertex(FVector(TopXY, Strip.TopZ)), Mesh.AppendVertex(FVector(BottomXY, Strip.TopZ - Depth))},
            FVector(XY, ShoulderZ)};
        Corners.Add(P, RockCorner);
        return RockCorner;
    };
    for (FIntPoint Cell : Strip.Cells)
    {
        const FDungeonValleyRockCorner V[]{Corner(Cell + Quad[0]), Corner(Cell + Quad[1]),
            Corner(Cell + Quad[2]), Corner(Cell + Quad[3])};
        Mesh.AppendTriangle(V[0].Caps.A, V[1].Caps.A, V[2].Caps.A);
        Mesh.AppendTriangle(V[0].Caps.A, V[2].Caps.A, V[3].Caps.A);
        Mesh.AppendTriangle(V[0].Caps.B, V[2].Caps.B, V[1].Caps.B);
        Mesh.AppendTriangle(V[0].Caps.B, V[3].Caps.B, V[2].Caps.B);
        for (int32 I = 0; I < 4; ++I)
        {
            if (Strip.Cells.Contains(Cell + Neighbors[I])) { continue; }
            const FDungeonValleyRockCorner& A = V[I];
            const FDungeonValleyRockCorner& B = V[(I + 1) % 4];
            if (Strip.bRoom)
            {
                DungeonValleyAppendFlatQuad(Mesh, Mesh.GetVertex(B.Caps.A), Mesh.GetVertex(A.Caps.A),
                    A.Shoulder, B.Shoulder);
                DungeonValleyAppendFlatQuad(Mesh, B.Shoulder, A.Shoulder,
                    Mesh.GetVertex(A.Caps.B), Mesh.GetVertex(B.Caps.B));
            }
            else
            {
                Mesh.AppendTriangle(B.Caps.A, A.Caps.A, A.Caps.B);
                Mesh.AppendTriangle(B.Caps.A, A.Caps.B, B.Caps.B);
            }
        }
    }
}

static constexpr double DungeonValleyButtressDepth{110.0};

static void DungeonValleyBuildButtress(UE::Geometry::FDynamicMesh3& Mesh, FVector2D Center, FVector2D Along, double Top, double Bottom)
{
    const FVector2D Inward(-Along.Y, Along.X);
    constexpr double BackHalfWidth = 192.0;
    constexpr double FrontHalfWidth = 82.0;
    constexpr double ShoulderScale = 0.68;
    const double ShoulderZ = Top - FMath::Min(240.0, (Top - Bottom) * 0.2);
    const FVector2D Front = Center + Inward * DungeonValleyButtressDepth;
    const FVector2D Shoulder = Center + Inward * (DungeonValleyButtressDepth * ShoulderScale);

    const FVector BackLeft(Center - Along * BackHalfWidth, Bottom);
    const FVector BackRight(Center + Along * BackHalfWidth, Bottom);
    const FVector FaceLeft(Front - Along * FrontHalfWidth, Bottom);
    const FVector FaceRight(Front + Along * FrontHalfWidth, Bottom);
    const FVector ShoulderBackLeft(Center - Along * (BackHalfWidth * ShoulderScale), ShoulderZ);
    const FVector ShoulderBackRight(Center + Along * (BackHalfWidth * ShoulderScale), ShoulderZ);
    const FVector ShoulderLeft(Shoulder - Along * (FrontHalfWidth * ShoulderScale), ShoulderZ);
    const FVector ShoulderRight(Shoulder + Along * (FrontHalfWidth * ShoulderScale), ShoulderZ);
    const FVector CrownLeft(ShoulderBackLeft.X, ShoulderBackLeft.Y, Top);
    const FVector CrownRight(ShoulderBackRight.X, ShoulderBackRight.Y, Top);

    DungeonValleyAppendFlatQuad(Mesh, FaceLeft, FaceRight, ShoulderRight, ShoulderLeft);
    DungeonValleyAppendFlatQuad(Mesh, BackLeft, FaceLeft, ShoulderLeft, ShoulderBackLeft);
    DungeonValleyAppendFlatQuad(Mesh, FaceRight, BackRight, ShoulderBackRight, ShoulderRight);
    DungeonValleyAppendFlatQuad(Mesh, BackRight, FaceRight, FaceLeft, BackLeft);
    DungeonValleyAppendFlatQuad(Mesh, ShoulderLeft, ShoulderRight, CrownRight, CrownLeft);
    const auto CapSide = [&Mesh](FVector A, FVector B, FVector C)
    {
        const int32 First = Mesh.AppendVertex(A);
        const int32 Second = Mesh.AppendVertex(B);
        const int32 Third = Mesh.AppendVertex(C);
        Mesh.AppendTriangle(First, Second, Third);
    };
    CapSide(ShoulderBackLeft, ShoulderLeft, CrownLeft);
    CapSide(ShoulderRight, ShoulderBackRight, CrownRight);
}

static void DungeonValleyBuildWall(FDungeonValley& Valley, const FBox2D& Bounds, double Top, double Bottom)
{
    auto& Mesh = Valley.Wall;
    const FVector2D Corners[] = {Bounds.Min, FVector2D(Bounds.Max.X, Bounds.Min.Y),
        Bounds.Max, FVector2D(Bounds.Min.X, Bounds.Max.Y)};
    constexpr int32 NumCorners = UE_ARRAY_COUNT(Corners);
    const double Bevel = FMath::Min(65.0, Bounds.GetSize().GetMin() * 0.2);
    TArray<FVector2D, TInlineAllocator<2 * NumCorners>> Inside;
    for (int32 I = 0; I < NumCorners; ++I)
    {
        const FVector2D Point = Corners[I];
        const FVector2D Prev = Point - Corners[(I + NumCorners - 1) % NumCorners];
        const FVector2D Next = Corners[(I + 1) % NumCorners] - Point;
        Inside.Add(Point - Prev.GetSafeNormal() * Bevel);
        Inside.Add(Point + Next.GetSafeNormal() * Bevel);
    }
    constexpr double Thickness = 100.0;
    TArray<FVector2D, TInlineAllocator<2 * NumCorners>> Outside;
    Outside.Reserve(Inside.Num());
    for (int32 I = 0; I < Inside.Num(); ++I)
    {
        const FVector2D Point = Inside[I];
        const FVector2D Prev = (Point - Inside[(I + Inside.Num() - 1) % Inside.Num()]).GetSafeNormal();
        const FVector2D Next = (Inside[(I + 1) % Inside.Num()] - Point).GetSafeNormal();
        const FVector2D Outward = FVector2D(Prev.Y + Next.Y, -Prev.X - Next.X);
        Outside.Add(Point + Outward * (Thickness / (1.0 + FVector2D::DotProduct(Prev, Next))));
    }
    // Draw the inside and the wall thickness. The open back allows the preview camera to orbit outside.
    for (int32 I = 0; I < Inside.Num(); ++I)
    {
        const int32 J = (I + 1) % Inside.Num();
        const FVector A(Inside[I], Bottom), B(Inside[J], Bottom);
        const FVector C(Inside[J], Top), D(Inside[I], Top);
        const FVector OuterA(Outside[I], Bottom), OuterB(Outside[J], Bottom);
        const FVector OuterC(Outside[J], Top), OuterD(Outside[I], Top);
        DungeonValleyAppendFlatQuad(Mesh, A, B, C, D);
        DungeonValleyAppendFlatQuad(Mesh, D, C, OuterC, OuterD);
        DungeonValleyAppendFlatQuad(Mesh, B, A, OuterA, OuterB);

        if (I % 2 == 0) { continue; } // The four short spans are the corner bevels.
        const FVector2D Edge = Inside[J] - Inside[I];
        const double Length = Edge.Length();
        // Leave corners and short returns plain. Divide longer faces into wide bays.
        const int32 Count = FMath::FloorToInt(Length / 1400.0 + 0.5);
        for (int32 Rib = 0; Rib < Count; ++Rib)
        {
            const FVector2D Center = Inside[I] + Edge * ((Rib + 0.5) / Count);
            DungeonValleyBuildButtress(Valley.Buttresses, Center, Edge / Length, Top, Bottom);
        }
    }
}

void FDungeonValley::Build(const FDungeonLayout& Layout, double WallOffset, double WallHeight, double WallDepth)
{
    const int32 CellSize = Layout.Instances[0].Data.CellSize;
    FRandomStream Random(Layout.Seed);
    const double OffsetX = Random.FRandRange(0.f, 256.f);
    const FVector2D RockSeed(OffsetX, Random.FRandRange(0.f, 256.f));
    const double RoomBottom = -FMath::Max(5000.0, WallDepth + 1000.0);
    for (const FDungeonLayoutInstance& Instance : Layout.Instances)
    {
        const FGameplayTag Family = Instance.Data.GetFamilyTag();
        const bool bRoom = Family == DungeonCraftTag_EntityRoom;
        if (bRoom || Family == DungeonCraftTag_EntityCorridor)
        {
            const FDungeonValleyRockStrip Strip = DungeonValleyCollectRock(Instance, bRoom);
            DungeonValleyBuildRock(*this, Strip, CellSize, RockSeed, RoomBottom);
        }
        for (FIntPoint Cell : Instance.Data.Grid.GetOccupiedCells().Positions)
        {
            OccupiedCells.Add(Instance.GridTransform.TransformCell(Cell) - FIntPoint(0, 1));
        }
    }

    for (FIntPoint Cell : OccupiedCells)
    {
        const FVector2D Min = FVector2D(Cell) * CellSize;
        DungeonBounds += Min;
        DungeonBounds += Min + FVector2D(CellSize);
    }
    DungeonValleyBuildWall(*this, DungeonBounds.ExpandBy(WallOffset + DungeonValleyButtressDepth), WallHeight, -WallDepth);
    UE::Geometry::FMeshNormals::QuickComputeVertexNormals(Mesh);
    UE::Geometry::FMeshNormals::QuickComputeVertexNormals(Wall);
    UE::Geometry::FMeshNormals::QuickComputeVertexNormals(Buttresses);
}
