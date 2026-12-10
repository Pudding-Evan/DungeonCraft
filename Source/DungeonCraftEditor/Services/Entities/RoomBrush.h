#pragma once

#include "CoreMinimal.h"
#include "Math/IntRect.h"

class UDungeonEntity;

struct FDungeonRoomBrushLayout
{
    TSet<FIntPoint> FloorCells;
    TArray<FIntPoint> AddedFloorCells;
    TSet<FIntPoint> RemovedFloorCells;
    TMap<FIntPoint, uint8> WallNeighbors;
};

class FRoomBrush
{
public:
    static bool BuildLayout(const UDungeonEntity& Entity, const FIntRect& Cells, double Height,
        FName Group, bool bErase, FDungeonRoomBrushLayout& Layout, FText& Error);
    // Erasing an empty area returns false without an error; all other failures provide an error.
    static bool Apply(UDungeonEntity& Entity, const FIntRect& Cells, double Height, FName Group, bool bErase,
        TArray<int32>& AddedPlacementIndices, FText& Error);
};
