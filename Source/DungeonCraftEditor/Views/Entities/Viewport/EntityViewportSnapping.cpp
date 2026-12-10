#include "Views/Entities/Viewport/EntityViewportSnapping.h"

#include "Views/Entities/Viewport/EntityViewportPreview.h"
#include "GameFramework/Actor.h"
#include "SceneManagement.h"

FVector FEntityViewportSnapping::GetGridOffset(const FDungeonElementPreview& Preview, const FVector& Pivot)
{
    const FBox& Bounds = Preview.GetBounds();
    if (Bounds.IsValid)
    {
        return FVector(Bounds.Min.X - Pivot.X, Bounds.Max.Y - Pivot.Y, 0);
    }
    return FVector::ZeroVector;
}

FVector FEntityViewportSnapping::SnapToPlaneGrid(const FVector& Position, double CellSize, int32 PlaneAxis)
{
    FVector Snapped = Position.GridSnap(CellSize);
    Snapped[PlaneAxis] = Position[PlaneAxis];
    return Snapped;
}

void FEntityViewportSnapping::SetEdgeDistance(double Value)
{
    if (FMath::IsFinite(Value)) { EdgeDistance = FMath::Clamp(Value, 0.1, 100.0); }
}

void FEntityViewportSnapping::CacheTargets(const FEntityViewportPreview& Preview, const TArray<int32>& Excluded)
{
    Targets.Reset();
    for (int32 Index = 0; Index < Preview.GetItems().Num(); ++Index)
    {
        if (const auto* Actor = Preview.GetItems()[Index]->GetActor(); Actor && Actor->IsTemporarilyHiddenInEditor()) { continue; }
        if (!Excluded.Contains(Index))
        {
            FDungeonEdgeSnap::GatherFaces(Preview.GetItems()[Index]->GetActor(), Targets);
        }
    }
}

FVector FEntityViewportSnapping::SnapEdges(const TArray<FDungeonSnapFace>& Moving, const FVector& Delta, uint8 AxisMask)
{
    return FDungeonEdgeSnap::Snap(Moving, Targets, Delta, AxisMask, EdgeDistance, Guides);
}

void FEntityViewportSnapping::Draw(FPrimitiveDrawInterface* PDI) const
{
    for (const FDungeonSnapGuide& Guide : Guides)
    {
        const FLinearColor Color(0.05f, 0.9f, 0.95f);
        PDI->DrawLine(Guide.Source, Guide.Target, Color, SDPG_Foreground, 2);
        for (int32 Axis = 0; Axis < 3; ++Axis)
        {
            if (Axis == Guide.Axis) { continue; }
            FVector Offset = FVector::ZeroVector;
            Offset[Axis] = 12;
            PDI->DrawLine(Guide.Target - Offset, Guide.Target + Offset, Color, SDPG_Foreground, 2);
        }
    }
}
