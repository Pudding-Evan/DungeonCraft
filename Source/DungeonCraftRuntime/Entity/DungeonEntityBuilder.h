#pragma once

#include "CoreMinimal.h"
#include "Containers/ArrayView.h"
#include "Entity/DungeonEntityInstanceData.h"
#include "Entity/DungeonEntityRules.h"

class UDungeonEntity;
struct FRandomStream;

struct FDungeonVegetationSample
{
    const UDungeonElement* Element;
    FTransform Pose;
    FVector2D BrushCenter;
};

class DCR_API FDungeonEntityBuilder
{
public:
    static constexpr int32 MaxRoomCells{1024};
    static constexpr int32 MaxCorridorLength{64};

    static bool Build(const UDungeonEntity& Entity, FDungeonEntityInstanceData& Result, FText& Error);
    static bool Build(const UDungeonEntity& Entity, const FDungeonEntityBuildParameters& Parameters,
        FDungeonEntityInstanceData& Result, FText& Error);
    static bool BuildDecorations(const FDungeonRoomDecorations& Settings, int32 Seed,
        TConstArrayView<int32> SealedOpenings, FDungeonEntityInstanceData& Instance, FText& Error);
    static void SampleVegetation(const FDungeonRoomDecorations& Settings, const FDungeonEntityInstanceData& Room,
        int32 Seed, TArray<FDungeonVegetationSample>& Samples);
    static FDungeonEntityGrid MakePassageGrid(int32 Width, int32 Length);
    static TArray<FDungeonEntityOpening> MakePassageOpenings(int32 Width, int32 Length, bool bCorner, const FDungeonOpeningRules& Rules);
    static bool ValidatePlacements(const TArray<FDungeonElementPlacement>& Placements, FText& Error);
    static bool ValidateOpenings(const FDungeonCellSet& WalkCells, const TArray<FDungeonEntityOpening>& Openings, FText& Error);
    // Indices come from a built room. Only straight pieces used by the closing walls are required.
    static bool SealRoomOpenings(const FDungeonRoomParts& Parts, TConstArrayView<int32> OpeningIndices,
        FDungeonEntityInstanceData& Room, FText& Error);
    static void GetWallNeighbors(const TSet<FIntPoint>& Floor, TMap<FIntPoint, uint8>& Neighbors);
    static bool ValidateRoomParts(const FDungeonRoomParts& Parts, int32 CellSize, FText& Error);
    // ValidateRoomParts must succeed before building the room perimeter.
    static bool BuildRoomWalls(const FDungeonRoomParts& Parts, const TMap<FIntPoint, uint8>& Neighbors,
        int32 CellSize, TArray<FDungeonElementPlacement>& Placements, FText& Error);
    static bool CutRoomOpenings(const FDungeonCellSet& Floor, const TArray<FDungeonEntityOpening>& Openings,
        int32 CellSize, TMap<FIntPoint, uint8>& Walls, FText& Error);

private:
    static bool ValidateRoomCellSize(int32 CellSize, FText& Error);
    static bool BuildWalls(const FDungeonRoomParts& Parts, const TMap<FIntPoint, uint8>& Neighbors,
        int32 CellSize, bool bSealingOpenings, TArray<FDungeonElementPlacement>& Placements, FText& Error,
        FDungeonCellSet* OutsideCells = nullptr);
    static bool BuildRoom(const UDungeonEntity& Entity, int32 Seed, FDungeonEntityInstanceData& Result, FText& Error);
    static bool GenerateRoomFloor(const FDungeonRoomGeneration& Settings, int32 CellSize, FRandomStream& Random,
        FDungeonCellSet& Floor, FText& Error);
    static bool GenerateRoomOpenings(const FDungeonRoomGeneration& Settings, const FDungeonOpeningRules& Rules,
        int32 CellSize, FRandomStream& Random,
        const TMap<FIntPoint, uint8>& Walls, TArray<FDungeonEntityOpening>& Openings, FText& Error);
    static bool BuildCorridor(const UDungeonEntity& Entity, const FDungeonCorridorParameters& Parameters,
        FDungeonEntityInstanceData& Result, FText& Error);
    static bool BuildDoor(const UDungeonEntity& Entity, FDungeonEntityInstanceData& Result, FText& Error);
};
