#pragma once

#include "EngineDefines.h"
#include "Entity/DungeonEntityGrid.h"

class FDungeonWalkGrid
{
public:
    bool Contains(FIntPoint Cell) const { return Cells.Contains(Cell); }
    int32 GetCellSize() const { return CellSize; }
    const TSet<FIntPoint>& GetCells() const { return Cells; }

    FIntPoint GetCellAt(const FVector& Location) const
    {
        return FIntPoint(FMath::FloorToInt(Location.X / CellSize), FMath::CeilToInt(Location.Y / CellSize));
    }

    FVector GetCellCenter(FIntPoint Cell) const
    {
        return FDungeonEntityGrid::GetCellCenter(FVector2D(Cell), CellSize);
    }

    FBox GetCellBounds(FIntPoint Cell) const
    {
        const double HalfSize = CellSize * 0.5;
        // Smart Object queries exclude their box edges. GetCellAt resolves shared edges exactly.
        const FVector Extent(HalfSize + UE_KINDA_SMALL_NUMBER, HalfSize + UE_KINDA_SMALL_NUMBER, HALF_WORLD_MAX);
        return FBox::BuildAABB(GetCellCenter(Cell), Extent);
    }

private:
    friend class UDungeonWorldSubsystem;

    int32 CellSize{0};
    TSet<FIntPoint> Cells;
};
