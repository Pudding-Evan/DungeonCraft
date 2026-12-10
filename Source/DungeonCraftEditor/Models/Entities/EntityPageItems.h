#pragma once

#include "AssetRegistry/AssetData.h"
#include "Entity/DungeonEntity.h"

enum class EDungeonCandidateGroup : uint8
{
    ManualRoom, ProceduralRoom, Corridor, Door, Unavailable
};

struct FDungeonEntityAssetItem
{
    FAssetData Asset;
    FText Name;
    TOptional<EDungeonRoomMode> RoomMode;
    FGameplayTagContainer Tags;
    FText Detail;
    FText Error;
    FDungeonEntityGrid Grid;
    FIntRect Bounds{0, 0, 0, 0};
    EDungeonCandidateGroup Group{EDungeonCandidateGroup::Unavailable};
    bool bHasPreview{false};
    bool bCanInclude{true};
};

struct FDungeonPlacementTreeItem
{
    int32 PlacementIndex{INDEX_NONE};
    FName GroupName;
    TArray<TSharedPtr<FDungeonPlacementTreeItem>> Children;
};
