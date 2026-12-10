#pragma once

#include "AssetRegistry/AssetData.h"
#include "GameplayTagContainer.h"

class UDungeonEntity;
struct FDungeonEntityAssetItem;
enum class EDungeonRoomMode : uint8;

class FEntityAssetEditor
{
public:
    static TArray<TSharedPtr<FDungeonEntityAssetItem>> ReadItems(TConstArrayView<FAssetData> Assets);
    static void PreparePreview(FDungeonEntityAssetItem& Item);
    static TOptional<EDungeonRoomMode> GetRoomMode(const FAssetData& Asset);

    static UDungeonEntity* CreateEntity(const FString& Name, const FString& Directory,
        FGameplayTag TypeTag, EDungeonRoomMode RoomMode, FText& Error);
    static UDungeonEntity* DuplicateEntity(UDungeonEntity& Entity, FText& Error);
    static bool RenameEntity(UDungeonEntity& Entity, const FString& Name, const FString& Directory, FText& Error);
    static bool SaveEntityWithDialog(UDungeonEntity& Entity, FText& Error);
    // Callers must release preview and Details references before deleting an asset.
    static bool DeleteEntityWithDialog(const FAssetData& Asset, FText& Error);

private:
    static bool ValidateName(const FString& Name, const FString& Directory, const UDungeonEntity* Ignored, FText& Error);
};
