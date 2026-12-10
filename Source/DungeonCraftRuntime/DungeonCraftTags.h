#pragma once

#include "NativeGameplayTags.h"

// Shared tags used by DungeonCraft behavior and asset filtering.
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_Element);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_ElementFloor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_ElementWall);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_ElementDoor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_ElementSupport);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_ElementProp);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_FloorDecor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_WallDecor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_Entities);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_EntityRoom);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_EntityCorridor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_EntityDoor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_OpeningStandard);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_OpeningDoor);
DCR_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DungeonCraftTag_OpeningPassage);

struct DCR_API FDungeonCraftTags
{
    static bool IsElementType(FGameplayTag Tag);
    static FGameplayTag GetElementType(const FGameplayTagContainer& Tags);
    static FGameplayTag GetEntityFamily(const FGameplayTagContainer& Tags);
};
