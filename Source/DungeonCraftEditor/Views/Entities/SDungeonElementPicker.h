#pragma once

#include "AssetRegistry/AssetData.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "GameplayTagContainer.h"
#include "Widgets/SCompoundWidget.h"

class FAssetThumbnailPool;
class FEntityPresenter;
struct FDungeonElementLibrary;
class SBox;
class IDetailGroup;
class IPropertyHandle;

DECLARE_DELEGATE_OneParam(FOnDungeonElementPicked, const FAssetData&);

class SDungeonElementPicker : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonElementPicker) : _Slot(EDungeonEntityElementSlot::Floor), _MultiSelectRoomFloors(false) {}
        SLATE_ARGUMENT(FText, Label)
        SLATE_ARGUMENT(TSharedPtr<FAssetThumbnailPool>, Pool)
        SLATE_ARGUMENT(EDungeonEntityElementSlot, Slot)
        SLATE_ARGUMENT(bool, MultiSelectRoomFloors)
        SLATE_ARGUMENT(TSharedPtr<IPropertyHandle>, DecorationProperty)
        SLATE_ARGUMENT(FGameplayTag, DecorationTag)
        SLATE_ATTRIBUTE(FAssetData, Asset)
        SLATE_EVENT(FOnDungeonElementPicked, OnPicked)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args, TSharedPtr<FEntityPresenter> InPresenter = nullptr);
    static void AddDecorationRow(IDetailGroup& Group, const TSharedRef<IPropertyHandle>& Property, FGameplayTag Tag,
        const TSharedRef<FAssetThumbnailPool>& Pool, TSharedPtr<FEntityPresenter> Presenter = nullptr);
    virtual void Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime) override;

private:
    const FDungeonDecorationList* GetDecorations() const;
    void ToggleDecoration(const FAssetData& Choice, bool bClearAll = false);
    void RefreshDecorationTiles();
    TSharedRef<SWidget> MakeTile(const FAssetData& Choice) const;
    TSharedRef<SWidget> MakeMenu();
    void RefreshTile(const FDungeonElementLibrary& Library);

    TSharedPtr<FEntityPresenter> Presenter;
    TSharedPtr<FAssetThumbnailPool> Pool;
    EDungeonEntityElementSlot Slot{EDungeonEntityElementSlot::Floor};
    FText Label;
    TSharedPtr<IPropertyHandle> DecorationProperty;
    FGameplayTag DecorationTag;
    TArray<TWeakObjectPtr<UDungeonElement>> DisplayedDecorations;
    TAttribute<FAssetData> Asset;
    FOnDungeonElementPicked OnPicked;
    bool bMultiSelectRoomFloors{false};
    FAssetData DisplayedAsset;
    TSharedPtr<SBox> SelectedTile;
};
