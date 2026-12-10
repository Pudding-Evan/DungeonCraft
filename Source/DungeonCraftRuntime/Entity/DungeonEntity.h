#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AssetRegistry/AssetData.h"
#include "Entity/DungeonEntityInstanceData.h"
#include "GameplayTagContainer.h"
#include "Element/DungeonElementPlacement.h"
#include "Entity/DungeonEntityGrid.h"
#include "Entity/DungeonEntityOpening.h"
#include "Entity/DungeonEntityRules.h"
#include "Generation/DungeonSeed.h"
#include "DungeonEntity.generated.h"

// Manual layouts store placements; procedural rooms store rules shared by generated instances.

UCLASS()
class DCR_API UDungeonEntity : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Entity")
    FText DisplayName;

    // Tags for the whole entity, separate from each element's tags.
    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Entity",
        meta = (Categories = "Craft.Entities", DisplayName = "Entity Tags", ToolTip = "Choose a Room, Corridor or Door tag and any additional entity labels."))
    FGameplayTagContainer Tags;

    FGameplayTag GetFamilyTag() const { return FDungeonCraftTags::GetEntityFamily(Tags); }

    UPROPERTY(EditAnywhere, Category = "Grid", meta = (ClampMin = "1", ClampMax = "10000", Units = "cm"))
    int32 CellSize{100};

    UPROPERTY(EditAnywhere, Category = "Grid", meta = (NoResetToDefault))
    TMap<FIntPoint, EDungeonGridLayer> CellOverrides;

    UPROPERTY(EditAnywhere, EditFixedSize, Category = "Openings", meta = (NoResetToDefault))
    TArray<FDungeonEntityOpening> Openings;

    UPROPERTY(EditAnywhere, AdvancedDisplay, Category = "Openings", meta = (NoResetToDefault,
        ToolTip = "Default tags are set by entity type. Edit these for special connections. Existing manual markers keep their own tags."))
    FDungeonOpeningRules OpeningRules;

    UPROPERTY(EditAnywhere, Category = "Entity")
    TArray<FDungeonElementPlacement> Placements;

    UPROPERTY(EditAnywhere, Category = "Authoring")
    TArray<FName> PlacementGroups;

    UPROPERTY(VisibleAnywhere, AssetRegistrySearchable, Category = "Entity")
    EDungeonRoomMode RoomMode{EDungeonRoomMode::Manual};

    // Editor Python assigns fitted prototypes when authoring manual rooms with the rectangle brush.
    UPROPERTY(meta = (PythonReadWrite))
    FDungeonRoomParts RoomParts;

    UPROPERTY(EditAnywhere, Category = "Room", meta = (ShowOnlyInnerProperties))
    FDungeonRoomGeneration RoomGeneration;

    UPROPERTY(EditAnywhere, Category = "Decorations", meta = (DisplayName = "Automatic Decorations"))
    FDungeonRoomDecorations Decorations;

#if WITH_EDITOR
    using Super::PreEditChange;
    virtual void PreEditChange(FProperty* Property) override;
    virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
    virtual void PostRename(UObject* OldOuter, FName OldName) override;

    UFUNCTION()
    bool FilterFloorDecoration(const FAssetData& Candidate) const;

    UFUNCTION()
    bool FilterWallDecoration(const FAssetData& Candidate) const;
#endif

#if WITH_EDITORONLY_DATA
    UPROPERTY(EditAnywhere, Category = "Preview", meta = (ClampMin = "1"))
    int32 PreviewSeed{FDungeonSeed::Default};
#endif

    UPROPERTY(EditAnywhere, Category = "Corridor", meta = (ShowOnlyInnerProperties))
    FDungeonCorridorRules Corridor;

    UPROPERTY(EditAnywhere, Category = "Corridor", meta = (ShowOnlyInnerProperties))
    FDungeonCorridorParameters CorridorPreview;

    UPROPERTY(EditAnywhere, Category = "Door", meta = (ShowOnlyInnerProperties))
    FDungeonDoorRules DoorRules;

    bool IsManualRoom() const { return GetFamilyTag() == DungeonCraftTag_EntityRoom && RoomMode == EDungeonRoomMode::Manual; }
    bool HasManualLayout() const { return !Placements.IsEmpty() || !CellOverrides.IsEmpty() || !Openings.IsEmpty() || !PlacementGroups.IsEmpty(); }
    TArray<FDungeonElementPlacement>& GetPlacements(int32 Part);
    const TArray<FDungeonElementPlacement>& GetPlacements(int32 Part) const;
    TMap<FIntPoint, EDungeonGridLayer>& GetCellOverrides(int32 Part);
    const TMap<FIntPoint, EDungeonGridLayer>& GetCellOverrides(int32 Part) const;
    bool BuildAutomaticGrid(int32 Part, FDungeonEntityGrid& Result, FText& Error) const;
    // Editor Python reads the same effective grid when authoring and checking room assets.
    UFUNCTION(meta = (PythonCallable))
    bool BuildEditedGrid(int32 Part, FDungeonEntityGrid& Result, FText& Error) const;
    TArray<FName>& GetPlacementGroups(int32 Part);
    const TArray<FName>& GetPlacementGroups(int32 Part) const;

#if WITH_EDITOR
    bool UsesPreviewSeed() const
    {
        const FGameplayTag Family = GetFamilyTag();
        return (Family == DungeonCraftTag_EntityRoom && RoomMode == EDungeonRoomMode::Procedural)
            || (FDungeonRoomDecorations::SupportsFloor(Family) && Decorations.bEnabled);
    }

    // The workbench and editor Python use the same seeded layout and decorations.
    UFUNCTION(meta = (PythonCallable))
    bool BuildPreview(int32 Seed, FDungeonEntityInstanceData& Result, FText& Error) const;
#endif

    // Asset authoring scripts validate the finished layout before saving.
    UFUNCTION(meta = (PythonCallable))
    bool ValidateLayout(FText& Error) const;

#if WITH_EDITOR
private:
    TMap<int32, TArray<FDungeonElementPlacement>> PlacementsBeforeEdit;
    TOptional<int32> CellSizeBeforeEdit;
    TOptional<FGameplayTag> FamilyBeforeTagsEdit;
    int32 WidthBeforeEdit{0};
#endif
};
