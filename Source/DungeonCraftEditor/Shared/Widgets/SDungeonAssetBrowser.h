#pragma once

#include "Models/DungeonAssetFilter.h"
#include "UObject/SoftObjectPath.h"
#include "Shared/Widgets/SDungeonTagFilter.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STileView.h"

// Each caller supplies the action and content for its rows.
template <typename ItemType>
class SDungeonAssetBrowser : public SCompoundWidget
{
public:
    using FItem = TSharedPtr<ItemType>;
    using FView = SListView<FItem>;
    using FMakeRow = TDelegate<TSharedRef<ITableRow>(FItem, const TSharedRef<STableViewBase>&, bool)>;
    using FFilterChanged = TDelegate<void(const FDungeonAssetFilter&)>;
    using FClick = typename FView::FOnMouseButtonClick;
    using FDoubleClick = typename FView::FOnMouseButtonDoubleClick;
    using FSelectionChanged = typename FView::FOnSelectionChanged;

    SLATE_BEGIN_ARGS(SDungeonAssetBrowser)
        : _Icons(false), _TileSize(112.0, 158.0), _SelectionMode(ESelectionMode::Single) {}
        SLATE_ARGUMENT(FText, Label)
        SLATE_ARGUMENT(FString, SettingsName)
        SLATE_ARGUMENT(FGameplayTag, RootTag)
        SLATE_ARGUMENT(bool, Icons)
        SLATE_ARGUMENT(FVector2D, TileSize)
        SLATE_ARGUMENT(ESelectionMode::Type, SelectionMode)
        SLATE_ATTRIBUTE(FText, Error)
        SLATE_EVENT(FMakeRow, OnMakeRow)
        SLATE_EVENT(FFilterChanged, OnFilterChanged)
        SLATE_EVENT(FClick, OnClicked)
        SLATE_EVENT(FDoubleClick, OnDoubleClicked)
        SLATE_EVENT(FSelectionChanged, OnSelectionChanged)
        SLATE_EVENT(FOnContextMenuOpening, OnContextMenuOpening)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Options = Args;
        ChildSlot
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
            [ SNew(STextBlock).Text(Options._Label).OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                .Font(FAppStyle::GetFontStyle("BoldFont")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
            [ SAssignNew(Search, SSearchBox).HintText(FText::FromString(TEXT("Search names or tags")))
                .OnTextChanged_Lambda([this](const FText& Text)
                {
                    if (bSyncing) { return; }
                    Filter.SetSearch(Text.ToString());
                    Refilter();
                    Options._OnFilterChanged.ExecuteIfBound(Filter);
                }) ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f)
                [ SAssignNew(Tags, SDungeonTagFilter).SettingsName(Args._SettingsName).RootTag(Args._RootTag)
                    .OnChanged_Lambda([this]
                    {
                        if (bSyncing) { return; }
                        Filter.Tags = Tags->GetSelectedTags();
                        Refilter();
                        Options._OnFilterChanged.ExecuteIfBound(Filter);
                    }) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
                [ SNew(SButton)
                    .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                    .Text(FText::FromString(TEXT("Clear Filters")))
                    .Visibility_Lambda([this]
                    {
                        return Filter.Search.IsEmpty() && Filter.Tags.IsEmpty()
                            ? EVisibility::Collapsed : EVisibility::Visible;
                    })
                    .OnClicked_Lambda([this]
                    {
                        SetFilter({});
                        Options._OnFilterChanged.ExecuteIfBound(Filter);
                        return FReply::Handled();
                    }) ] ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 3)
            [ SNew(STextBlock).Text_Lambda([this]
                { return FText::Format(FText::FromString(TEXT("{0} / {1}")), FText::AsNumber(Visible.Num()), FText::AsNumber(Items.Num())); }) ]
            + SVerticalBox::Slot().FillHeight(1)
            [ SNew(SOverlay)
                + SOverlay::Slot()
                [ MakeView() ]
                + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(6)
                [ SNew(STextBlock).AutoWrapText(true)
                    .Visibility_Lambda([this] { return Visible.IsEmpty() || !Options._Error.Get(FText::GetEmpty()).IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                    .Text_Lambda([this]
                    {
                        const FText Message = Options._Error.Get(FText::GetEmpty());
                        return Message.IsEmpty() ? FText::FromString(TEXT("No matching items.")) : Message;
                    }) ] ] ];
    }

    void SetItems(const TArray<FItem>& InItems) { Items = InItems; Refilter(); }
    void SetFilter(const FDungeonAssetFilter& Value)
    {
        if (Filter.Search == Value.Search && Filter.Tags == Value.Tags) { return; }
        TGuardValue<bool> Guard(bSyncing, true);
        Filter = Value;
        if (Search->GetText().ToString().TrimStartAndEnd() != Value.Search) { Search->SetText(FText::FromString(Value.Search)); }
        Tags->SetSelectedTags(Value.Tags);
        Refilter();
    }
    void SelectPaths(const TArray<FSoftObjectPath>& Paths)
    {
        TGuardValue<bool> Guard(bSyncing, true);
        View->ClearSelection();
        for (const FItem& Item : Visible)
        {
            if (Paths.Contains(Item->Asset.GetSoftObjectPath())) { View->SetItemSelection(Item, true); }
        }
    }
    TArray<FSoftObjectPath> GetSelectedPaths() const
    {
        TArray<FSoftObjectPath> Paths;
        for (const FItem& Item : View->GetSelectedItems()) { Paths.Add(Item->Asset.GetSoftObjectPath()); }
        return Paths;
    }
    const TSharedPtr<FView>& GetView() const { return View; }
    bool IsSearching() const { return Search->HasKeyboardFocus() || Search->HasFocusedDescendants(); }

private:
    TSharedRef<SWidget> MakeView()
    {
        const auto MakeRow = [this](FItem Item, const TSharedRef<STableViewBase>& Owner)
            { return Options._OnMakeRow.Execute(Item, Owner, Options._Icons); };
        const auto Bind = [this](auto& Args)
        {
            Args.ListItemsSource(&Visible).SelectionMode(Options._SelectionMode)
                .OnMouseButtonClick(Options._OnClicked).OnMouseButtonDoubleClick(Options._OnDoubleClicked)
                .OnContextMenuOpening(Options._OnContextMenuOpening)
                .OnSelectionChanged_Lambda([this](FItem Item, ESelectInfo::Type How)
                    { if (!bSyncing) { Options._OnSelectionChanged.ExecuteIfBound(Item, How); } });
        };
        if (Options._Icons)
        {
            using FTiles = STileView<FItem>;
            typename FTiles::FArguments Args;
            Bind(Args);
            Args.ItemWidth(Options._TileSize.X).ItemHeight(Options._TileSize.Y).OnGenerateTile_Lambda(MakeRow);
            View = SArgumentNew(Args, FTiles);
        }
        else
        {
            typename FView::FArguments Args;
            Bind(Args);
            Args.OnGenerateRow_Lambda(MakeRow);
            View = SArgumentNew(Args, FView);
        }
        return View.ToSharedRef();
    }

    void Refilter()
    {
        const TArray<FSoftObjectPath> Selected = GetSelectedPaths();
        Visible = Filter.FilterItems(Items);
        SelectPaths(Selected);
        View->RequestListRefresh();
    }

    FArguments Options;
    FDungeonAssetFilter Filter;
    TArray<FItem> Items;
    TArray<FItem> Visible;
    TSharedPtr<FView> View;
    TSharedPtr<SSearchBox> Search;
    TSharedPtr<SDungeonTagFilter> Tags;
    bool bSyncing{false};
};
