#pragma once

#include "Models/Dungeons/DungeonPageItems.h"
#include "Widgets/SCompoundWidget.h"
#include "Shared/Widgets/SDungeonAssetBrowser.h"

class FDungeonPresenter;
class UDungeonEntity;

class SDungeonEntityChecklist final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntityChecklist) {}
        SLATE_ARGUMENT(TSharedPtr<FDungeonPresenter>, Presenter)
        SLATE_EVENT(TDelegate<void(UDungeonEntity*)>, OnEditEntity)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    void Refresh();
    bool IsSearching() const;

private:
    void Filter();
    FText GroupLabel(EDungeonCandidateGroup Group, const TCHAR* Label) const;
    TSharedRef<ITableRow> MakeRow(TSharedPtr<FDungeonEntityAssetItem> Item, const TSharedRef<STableViewBase>& Owner, bool bIcons);

    TSharedPtr<FDungeonPresenter> Presenter;
    TDelegate<void(UDungeonEntity*)> OnEditEntity;
    TSharedPtr<SDungeonAssetBrowser<FDungeonEntityAssetItem>> Browser;
    EDungeonCandidateGroup ActiveGroup{EDungeonCandidateGroup::ManualRoom};
};
