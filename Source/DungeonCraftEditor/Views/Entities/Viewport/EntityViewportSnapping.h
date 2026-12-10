#pragma once

#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "Services/Entities/DungeonEdgeSnap.h"

class FDungeonElementPreview;
class FEntityViewportPreview;
class FPrimitiveDrawInterface;

class FEntityViewportSnapping
{
public:
    void SetEnabled(bool bValue) { bEnabled = bValue; Guides.Reset(); }
    bool IsEnabled() const { return bEnabled; }
    void SetMode(EDungeonSnapMode Value) { Mode = Value; }
    EDungeonSnapMode GetMode() const { return Mode; }
    void SetEdgeDistance(double Value);
    double GetEdgeDistance() const { return EdgeDistance; }

    static FVector GetGridOffset(const FDungeonElementPreview& Item, const FVector& Pivot);
    static FVector SnapToPlaneGrid(const FVector& Position, double CellSize, int32 PlaneAxis);
    void CacheTargets(const FEntityViewportPreview& Preview, const TArray<int32>& Excluded);
    FVector SnapEdges(const TArray<FDungeonSnapFace>& Moving, const FVector& Delta, uint8 AxisMask);
    void ClearGuides() { Guides.Reset(); }
    void Draw(FPrimitiveDrawInterface* PDI) const;

private:
    bool bEnabled{true};
    EDungeonSnapMode Mode{EDungeonSnapMode::Grid};
    double EdgeDistance{10};
    TArray<FDungeonSnapFace> Targets;
    TArray<FDungeonSnapGuide> Guides;
};
