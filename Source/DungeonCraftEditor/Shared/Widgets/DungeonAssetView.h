#pragma once

#include "AssetRegistry/AssetData.h"
#include "GameplayTagContainer.h"
#include "Widgets/SWidget.h"

class FAssetThumbnailPool;
struct FDungeonElementListItem;
struct FDungeonEntityAssetItem;

struct FDungeonAssetView
{
    using FPick = TDelegate<void(const FAssetData&)>;
    using FIsPicked = TDelegate<bool(const FAssetData&)>;
    static TSharedRef<SWidget> Element(const FDungeonElementListItem& Item, const TSharedPtr<FAssetThumbnailPool>& Pool, bool bIcons, float Size = 96.f);
    static TSharedRef<SWidget> Entity(const TSharedPtr<FDungeonEntityAssetItem>& Item, bool bIcons);
    static TSharedRef<SWidget> PickElements(const FText& Label, FGameplayTag Root, const TArray<TSharedPtr<FDungeonElementListItem>>& Choices,
        const TSharedPtr<FAssetThumbnailPool>& Pool, const FText& Error, FPick Pick, const FSoftObjectPath& Selected, FIsPicked IsPicked = {});
};
