#pragma once

#include "AssetRegistry/AssetData.h"
#include "Element/DungeonElement.h"

struct FDungeonElementListItem
{
    FAssetData Asset;
    FText Name;
    FGameplayTagContainer Tags;
    EDungeonWallShape WallShape{EDungeonWallShape::Unspecified};
};

struct FDungeonElementLibrary
{
    FString Directory;
    FText Error;
    TArray<TSharedPtr<FDungeonElementListItem>> Items;
};
