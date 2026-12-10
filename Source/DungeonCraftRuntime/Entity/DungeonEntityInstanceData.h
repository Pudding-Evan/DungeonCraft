#pragma once

#include "CoreMinimal.h"
#include "Element/DungeonElementPlacement.h"
#include "Entity/DungeonEntityGrid.h"
#include "Entity/DungeonEntityOpening.h"
#include "GameplayTagContainer.h"
#include "DungeonEntityInstanceData.generated.h"

// One spawned entity owns its layout snapshot.
USTRUCT()
struct DCR_API FDungeonEntityInstanceData
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    FGameplayTagContainer Tags;

    FGameplayTag GetFamilyTag() const { return FDungeonCraftTags::GetEntityFamily(Tags); }

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    int32 CellSize{100};

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    FDungeonEntityGrid Grid;

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    TArray<FDungeonEntityOpening> Openings;

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    TArray<FDungeonElementPlacement> Placements;

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    TArray<FDungeonElementPlacement> Decorations;

    UPROPERTY(VisibleAnywhere, Category = "Entity")
    int32 VegetationSeed{1};
};
