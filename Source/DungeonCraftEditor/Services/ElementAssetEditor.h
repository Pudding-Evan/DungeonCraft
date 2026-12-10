#pragma once

#include "AssetRegistry/AssetData.h"
#include "Element/DungeonElement.h"
#include "GameplayTagContainer.h"
#include "UObject/StrongObjectPtr.h"

struct FDungeonElementCreateResult
{
    // A failed save still returns the created asset.
    TStrongObjectPtr<UDungeonElement> Element;
    bool bSaved{false};
    FText Error;
};

class FElementAssetEditor
{
public:
    static FAssetData GetThumbnailAsset(const FAssetData& Asset);
    static FString MakeAssetName(const FString& Name);

    // Change the display name without changing the asset path. Records an undo transaction.
    static bool SetDisplayName(UDungeonElement* Element, const FText& Name, const FString& Directory, FText& Error);
    static FDungeonElementCreateResult CreateAndSaveWithDialog(UDungeonElement* Draft, const FString& Directory);
    static bool SaveElementsWithDialog(const TArray<FAssetData>& Assets, const FString& Directory, FText& Error);
    // Callers must release preview and Details references before deleting assets.
    static int32 DeleteElementsWithDialog(const TArray<FAssetData>& Assets, const FString& Directory, FText& Error);
};
