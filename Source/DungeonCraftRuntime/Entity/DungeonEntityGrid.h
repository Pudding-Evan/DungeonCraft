#pragma once

#include "CoreMinimal.h"
#include "Math/IntRect.h"
#include "DungeonEntityGrid.generated.h"

struct FDungeonElementPlacement;

UENUM()
enum class EDungeonGridLayer : uint8
{
    Walk,
    Border,
    Placement,
    Empty
};

struct DCR_API FDungeonGridTransform
{
    FIntPoint Origin{FIntPoint::ZeroValue};
    int32 QuarterTurns{0};

    static FIntPoint Rotate(FIntPoint Value, int32 Turns);
    FIntPoint TransformDirection(FIntPoint Direction) const { return Rotate(Direction, QuarterTurns); }
    FIntPoint TransformPointTwice(FIntPoint Point) const { return Origin * 2 + TransformDirection(Point); }
    FIntPoint TransformCell(FIntPoint Cell) const;
    FDungeonGridTransform Inverse() const;
    FTransform ToWorldTransform(int32 CellSize) const;
};

// Each index identifies the top-left (minimum X, maximum Y) corner in the top view.
USTRUCT()
struct DCR_API FDungeonCellSet
{
    GENERATED_BODY()

    static constexpr int32 MaxCoordinate{1000000};
    static constexpr int32 MaxCells{65536};

    UPROPERTY(VisibleAnywhere, Category = "Grid")
    TSet<FIntPoint> Positions;

    static bool IsInBounds(FIntPoint Cell)
    {
        return Cell.X >= -MaxCoordinate && Cell.X <= MaxCoordinate && Cell.Y >= -MaxCoordinate && Cell.Y <= MaxCoordinate;
    }
    bool AddBoxXY(const FBox& Bounds, int32 CellSize);
    bool AddBoxXY(const FBox& LocalBounds, const FTransform& Transform, int32 CellSize);
    FIntRect GetBounds() const;
    bool IsConnected() const;
    bool operator==(const FDungeonCellSet& Other) const;
    bool operator!=(const FDungeonCellSet& Other) const { return !(*this == Other); }
};

USTRUCT()
struct DCR_API FDungeonEntityGrid
{
    GENERATED_BODY()

    static FVector GetCellCenter(FVector2D Cell, int32 CellSize)
    {
        return FVector((Cell.X + 0.5) * CellSize, (Cell.Y - 0.5) * CellSize, 0);
    }

    // In doubled coordinates, adjacent cells share one exact edge midpoint in either direction.
    static FIntPoint EdgeCenterTwice(FIntPoint A, FIntPoint B) { return A + B + FIntPoint(1, -1); }

    UPROPERTY(VisibleAnywhere, Category = "Grid")
    FDungeonCellSet WalkCells;

    UPROPERTY(VisibleAnywhere, Category = "Grid")
    FDungeonCellSet BorderCells;

    UPROPERTY(VisibleAnywhere, Category = "Grid")
    FDungeonCellSet PlacementCells;

    // A corridor supplies its fixed passage as the initial walk area.
    static bool FromPlacements(const TArray<FDungeonElementPlacement>& Placements, int32 CellSize,
        const FDungeonCellSet& FixedWalk, FDungeonEntityGrid& Result, FText& Error);
    EDungeonGridLayer GetLayer(FIntPoint Cell) const;
    void SetLayer(FIntPoint Cell, EDungeonGridLayer Layer);
    const FDungeonCellSet* GetCells(EDungeonGridLayer Layer) const;
#if WITH_EDITOR
    static void RepaintPlacementCells(const FDungeonElementPlacement& Placement, int32 CellSize,
        TMap<FIntPoint, EDungeonGridLayer>& Edits);
    static void RepaintChangedPlacements(TConstArrayView<FDungeonElementPlacement> Before,
        TConstArrayView<FDungeonElementPlacement> After, int32 CellSize, TMap<FIntPoint, EDungeonGridLayer>& Edits);
#endif
    bool ApplyOverrides(const TMap<FIntPoint, EDungeonGridLayer>& Overrides, FText& Error, bool bFixedPassage = false);
    bool IsOccupied(FIntPoint Cell) const;
    FDungeonCellSet GetOccupiedCells() const;
    bool IsEmpty() const { return WalkCells.Positions.IsEmpty() && BorderCells.Positions.IsEmpty() && PlacementCells.Positions.IsEmpty(); }
    bool IsValid() const;
};
