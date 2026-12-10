#pragma once

#include "CoreMinimal.h"
#include "Element/DungeonElementPlacement.h"
#include "Entity/DungeonEntityGrid.h"
#include "Generation/DungeonSeed.h"
#include "DungeonEntityRules.generated.h"

class UPCGGraphInterface;

UENUM()
enum class EDungeonRoomMode : uint8
{
    Manual,
    Procedural
};

UENUM()
enum class EDungeonCorridorTurn : uint8
{
    None,
    Left,
    Right
};

UENUM()
enum class EDungeonRoomShape : uint8
{
    Rectangle,
    RectangleUnion UMETA(DisplayName = "Rectangle Union")
};

USTRUCT()
struct DCR_API FDungeonVegetationPalette
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Vegetation", meta = (DisplayName = "Grass Meshes"))
    TArray<TObjectPtr<UDungeonElement>> Grass;

    UPROPERTY(EditAnywhere, Category = "Vegetation", meta = (DisplayName = "Flower Meshes"))
    TArray<TObjectPtr<UDungeonElement>> Flowers;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Grass Patches per 10 m²", ClampMin = "0", ClampMax = "20"))
    float GrassDensity{1.f};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Patch Radius (cm)", ClampMin = "10", ClampMax = "200"))
    float BrushRadius{78.f};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Grass Tufts per m² at Center", ClampMin = "0", ClampMax = "200"))
    float TuftDensity{58.f};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Flowers per m² at Center", ClampMin = "0", ClampMax = "30"))
    float FlowerDensity{3.f};

    bool Validate(FText& Error) const;
};

USTRUCT()
struct FDungeonRoomDecorations : public FDungeonVegetationPalette
{
    GENERATED_BODY()

    static bool SupportsWalls(FGameplayTag Family) { return Family == DungeonCraftTag_EntityRoom; }
    static bool SupportsFloor(FGameplayTag Family) { return Family == DungeonCraftTag_EntityRoom || Family == DungeonCraftTag_EntityCorridor; }

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Generate Decorations"))
    bool bEnabled{false};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled", DisplayName = "Floor Decorations"))
    bool bFloor{true};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bFloor", DisplayName = "Floor Vegetation Graph"))
    TObjectPtr<UPCGGraphInterface> VegetationGraph;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bFloor", ClampMin = "0", ClampMax = "20", DisplayName = "Stone Groups per 10 m²", ToolTip = "Each group scatters 3 to 5 pieces within one meter of a stone joint."))
    float PebbleDensity{0.7f};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bFloor", GetAssetFilter = "FilterFloorDecoration"))
    TArray<TObjectPtr<UDungeonElement>> Pebbles;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled", DisplayName = "Wall Decorations"))
    bool bWalls{true};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bWalls", ClampMin = "0", ClampMax = "16"))
    int32 MaxBannersPerWall{2};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bWalls", GetAssetFilter = "FilterWallDecoration"))
    TArray<TObjectPtr<UDungeonElement>> Banners;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bWalls", GetAssetFilter = "FilterWallDecoration"))
    TArray<TObjectPtr<UDungeonElement>> WallAccents;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bWalls", ClampMin = "0", ClampMax = "1", DisplayName = "Corner Moss Chance"))
    float CornerMossChance{1.f};

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (EditCondition = "bEnabled && bWalls", GetAssetFilter = "FilterWallDecoration",
        DisplayName = "Corner Moss", ToolTip = "The two arms extend into local +X and -Y from the inside corner."))
    TArray<TObjectPtr<UDungeonElement>> WallFootMoss;
};

USTRUCT()
struct FDungeonRoomGeneration
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (DisplayName = "Room Shape"))
    EDungeonRoomShape Shape{EDungeonRoomShape::Rectangle};

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "1", DisplayName = "Minimum Width / Depth (cells)", ToolTip = "Walkable AABB size. Outer walls are not included."))
    FIntPoint MinSize{6, 6};

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "1", DisplayName = "Maximum Width / Depth (cells)", ToolTip = "Walkable AABB size. Outer walls are not included."))
    FIntPoint MaxSize{12, 12};

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "2", ClampMax = "32", EditCondition = "Shape == EDungeonRoomShape::RectangleUnion", EditConditionHides))
    int32 MinRectangles{2};

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "2", ClampMax = "32", EditCondition = "Shape == EDungeonRoomShape::RectangleUnion", EditConditionHides))
    int32 MaxRectangles{4};

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "3", DisplayName = "Minimum Rectangle Side (cells)",
        ToolTip = "Minimum width and depth of each rectangle in the union.", EditCondition = "Shape == EDungeonRoomShape::RectangleUnion", EditConditionHides))
    int32 MinRectangleSideInCells{3};

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (ClampMin = "0", ClampMax = "64"))
    int32 MinOpenings{2};

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (ClampMin = "0", ClampMax = "64"))
    int32 MaxOpenings{4};

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (ClampMin = "1", ClampMax = "64", DisplayName = "Opening Width (cells)", ToolTip = "Must span complete 1m wall modules. Openings leave at least 1m of wall beside corners and each other."))
    int32 OpeningWidthInCells{1};
};

USTRUCT()
struct FDungeonCorridorSegment
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Path", meta = (ClampMin = "1", ClampMax = "64"))
    int32 Length{3};

    UPROPERTY(EditAnywhere, Category = "Path")
    EDungeonCorridorTurn TurnAfter{EDungeonCorridorTurn::None};

    FDungeonGridTransform GetTurnExit(FDungeonGridTransform EndOfStraight, int32 Width) const
    {
        if (TurnAfter == EDungeonCorridorTurn::Left)
        {
            EndOfStraight.QuarterTurns = (EndOfStraight.QuarterTurns + 1) & 3;
        }
        else if (TurnAfter == EDungeonCorridorTurn::Right)
        {
            // A right turn uses the authored left corner in reverse and exits across its width.
            EndOfStraight.Origin += EndOfStraight.TransformDirection(FIntPoint(Width, -Width));
            EndOfStraight.QuarterTurns = (EndOfStraight.QuarterTurns + 3) & 3;
        }
        return EndOfStraight;
    }
};

USTRUCT()
struct FDungeonCorridorParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Preview", meta = (TitleProperty = "Length"))
    TArray<FDungeonCorridorSegment> Segments{FDungeonCorridorSegment()};
};

USTRUCT()
struct DCR_API FDungeonRoomParts
{
    GENERATED_BODY()

    // Asset authoring scripts can assign the same fitted prototypes as the room picker.
    UPROPERTY(meta = (PythonReadWrite))
    TArray<FDungeonElementPlacement> Floors;

    UPROPERTY()
    FDungeonElementPlacement Wall1m;

    UPROPERTY()
    FDungeonElementPlacement Wall2m;

    UPROPERTY()
    FDungeonElementPlacement Corner;

    UPROPERTY()
    FDungeonElementPlacement InnerCorner;

    FDungeonElementPlacement MakeFloorPlacement(FIntPoint Cell, int32 CellSize, double Height, int32 Seed) const;
};

USTRUCT()
struct FDungeonDoorRules
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "1", ClampMax = "2"))
    int32 Width{1};

    UPROPERTY()
    FDungeonElementPlacement Door;

    UPROPERTY()
    FVector2D DoorFootprint{FVector2D::ZeroVector};

    UPROPERTY()
    FDungeonElementPlacement Floor;
};

USTRUCT()
struct FDungeonCorridorPart
{
    GENERATED_BODY()

    UPROPERTY()
    TMap<FIntPoint, EDungeonGridLayer> CellOverrides;

    UPROPERTY()
    TArray<FDungeonElementPlacement> Placements;

    UPROPERTY()
    TArray<FName> PlacementGroups;
};

USTRUCT()
struct FDungeonCorridorRules
{
    GENERATED_BODY()

    static constexpr int32 Short{0};
    static constexpr int32 Long{1};
    static constexpr int32 Corner{2};
    static constexpr int32 PartCount{3};

    UPROPERTY(EditAnywhere, Category = "Corridor", meta = (ClampMin = "1", ClampMax = "2"))
    int32 Width{1};

    UPROPERTY()
    FDungeonCorridorPart Parts[3];
};

struct FDungeonEntityBuildParameters
{
    int32 Seed{FDungeonSeed::Default};
    FDungeonCorridorParameters Corridor;
    bool bDeferDecorations{false};
};
