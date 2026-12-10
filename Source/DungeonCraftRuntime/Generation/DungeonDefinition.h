#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Generation/DungeonSeed.h"
#include "DungeonDefinition.generated.h"

class UDungeonEntity;
class UDungeonWorldSettings;
struct FDungeonEntityInstanceData;

USTRUCT()
struct DCR_API FDungeonCavernSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Outer Wall", meta = (ClampMin = "0", ForceUnits = "m", DisplayName = "Wall Height Above Floor"))
    float WallHeight{30.f};

    UPROPERTY(EditAnywhere, Category = "Outer Wall", meta = (ClampMin = "0", ForceUnits = "m", DisplayName = "Wall Depth Below Floor"))
    float WallDepth{50.f};

    UPROPERTY(EditAnywhere, Category = "Depth Fog", meta = (ClampMin = "0", UIMax = "0.5", DisplayName = "Floor-Level Fog Density", ToolTip = "Fog density outside rooms and corridors at floor height."))
    float FloorFogDensity{0.16f};

    UPROPERTY(EditAnywhere, Category = "Depth Fog", meta = (ClampMin = "5", UIMax = "50", ForceUnits = "m", ToolTip = "Vertical distance over which fog doubles in density. Smaller values make it thicken faster below floor level."))
    float FogDensityDoublingDepth{10.f};

    UPROPERTY(EditAnywhere, Category = "Depth Fog", meta = (HideAlphaChannel))
    FLinearColor FogColor{0.23f, 0.29f, 0.36f};

    UPROPERTY(EditAnywhere, Category = "Depth Fog", meta = (ClampMin = "0", UIMax = "1", ToolTip = "Adds soft light to the fog in places that do not receive much light from the scene."))
    float FogFill{0.15f};

    bool ValidateFog(FText& Error) const;
};

USTRUCT()
struct DCR_API FDungeonGenerationSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Rooms", meta = (ClampMin = "2", ClampMax = "64"))
    int32 MinRooms{12};

    UPROPERTY(EditAnywhere, Category = "Rooms", meta = (ClampMin = "2", ClampMax = "64"))
    int32 MaxRooms{18};

    UPROPERTY(EditAnywhere, Category = "Rooms", meta = (ClampMin = "0", ClampMax = "64"))
    int32 MinManualRooms{4};

    UPROPERTY(EditAnywhere, Category = "Rooms", meta = (ClampMin = "0", ClampMax = "64", ToolTip = "Capped by the total rooms drawn for this seed. Each manual room asset can appear once."))
    int32 MaxManualRooms{8};

    UPROPERTY(EditAnywhere, Category = "Rooms", meta = (ClampMin = "2", ClampMax = "8"))
    int32 MaxConnectionsPerRoom{4};

    UPROPERTY(EditAnywhere, Category = "Layout", meta = (ClampMin = "0", ClampMax = "1", ToolTip = "Prefer growing branches from shallower rooms instead of extending the deepest frontier."))
    float Branching{0.65f};

    UPROPERTY(EditAnywhere, Category = "Layout", meta = (ClampMin = "0", ClampMax = "1", ToolTip = "Chance to grow paired side rooms or continue along the entrance axis. The openings and available space must fit."))
    float LocalSymmetry{0.6f};

    UPROPERTY(EditAnywhere, Category = "Layout", meta = (ClampMin = "0", ClampMax = "16", ToolTip = "Target number of extra connections. The result reports how many fit and warns when the target is not reached."))
    int32 LoopCount{2};

    UPROPERTY(EditAnywhere, Category = "Corridors", meta = (ClampMin = "1", ClampMax = "64"))
    int32 MinCorridorLength{1};

    UPROPERTY(EditAnywhere, Category = "Corridors", meta = (ClampMin = "1", ClampMax = "64"))
    int32 MaxCorridorLength{8};

    UPROPERTY(EditAnywhere, Category = "Corridors", meta = (ClampMin = "0", ClampMax = "2"))
    int32 MaxCorridorTurns{2};

    UPROPERTY(EditAnywhere, Category = "Doors", meta = (ClampMin = "0", ClampMax = "1", ToolTip = "Chance of a door at each room entrance when both a door and a direct corridor connection are compatible."))
    float DoorChance{0.55f};

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "Search", meta = (ClampMin = "16", ClampMax = "512"))
    int32 CandidateBudget{96};

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "Search", meta = (ClampMin = "1", ClampMax = "16"))
    int32 RetryCount{6};
};

UCLASS()
class DCR_API UDungeonDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Dungeon")
    FText DisplayName;

    UPROPERTY(EditAnywhere, Category = "World", meta = (ToolTip = "Shared cavern material and mesh overrides."))
    TObjectPtr<UDungeonWorldSettings> WorldSettings;

    // The editor presents these as a searchable library of entity footprints.
    UPROPERTY()
    TArray<TObjectPtr<UDungeonEntity>> Catalog;

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ShowOnlyInnerProperties))
    FDungeonGenerationSettings Settings;

    UPROPERTY(EditAnywhere, Category = "Cavern", meta = (ClampMin = "0", ForceUnits = "m", ToolTip = "Clearance from the dungeon's rectangular bounds to the front of the outer wall buttresses."))
    float OuterWallOffset{10.f};

    UPROPERTY(EditAnywhere, Category = "Cavern")
    FDungeonCavernSettings CavernSettings;

    UPROPERTY(EditAnywhere, Category = "Generation", meta = (ClampMin = "1", DisplayName = "Dungeon Seed", ToolTip = "Drives the dungeon layout and floor vegetation in preview and play."))
    int32 PreviewSeed{FDungeonSeed::Default};

    // Generation reuses manual rooms, doors and minimum-length corridors built during validation.
    bool ValidateConfiguration(FText& Error,
        TMap<const UDungeonEntity*, FDungeonEntityInstanceData>* FixedTemplates = nullptr) const;
};
