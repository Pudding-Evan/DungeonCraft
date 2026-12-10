#pragma once

#include "Models/Elements/ElementListItem.h"
#include "Widgets/SCompoundWidget.h"
#include "Shared/Widgets/SDungeonAssetBrowser.h"

class IDetailsView;
class FElementLibraryPresenter;
class FAssetThumbnailPool;
class SBox;
class SDungeonElementViewport;
class SEditableTextBox;
class SWindow;

class SDungeonElementPanel : public SCompoundWidget
{
public:
    using FElementAction = TDelegate<void(const FAssetData&)>;

    SLATE_BEGIN_ARGS(SDungeonElementPanel) : _CanPlaceElements(false) {}
        SLATE_ATTRIBUTE(bool, CanPlaceElements)
        SLATE_EVENT(FElementAction, OnElementSelected)
        SLATE_EVENT(FElementAction, OnElementClicked)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual ~SDungeonElementPanel() override;
    virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;
    void SelectElement(const FSoftObjectPath& Asset, bool bOpenDetails);

private:
    void CreateDetailsView();
    TSharedRef<SWidget> MakeToolbar();
    TSharedRef<SWidget> MakeAssetList();
    TSharedRef<SWidget> MakeDetailsPanel();

    TSharedRef<ITableRow> MakeElementRow(TSharedPtr<FDungeonElementListItem> Item, const TSharedRef<STableViewBase>& OwnerTable, bool bIcons);
    void ReloadElements(const TArray<FSoftObjectPath>& Selection, bool bRescan = false);
    void ApplyFilters();
    void RebuildVisibleList(const TArray<FSoftObjectPath>& Selection);
    void UpdateSelection();
    void ShowDetails(TSharedPtr<FDungeonElementListItem> Item);
    void CloseDetails();
    FReply DragElement(const FGeometry& Geometry, const FPointerEvent& Event, TSharedPtr<FDungeonElementListItem> Item);

    bool HasSelection() const;
    TArray<FAssetData> GetSelectedAssets() const;
    TArray<FSoftObjectPath> GetSelectedPaths() const;

    FReply AddElement();
    FReply SaveElements();
    FReply DeleteElements();
    void ClearSelectionForDelete();
    FReply RefreshElements();

    void OnNameCommitted(const FText& Text, ETextCommit::Type CommitType);
    void ShowCreatedElement(const FSoftObjectPath& Asset);
    void OnElementEdited(UDungeonElement* Element);
    void OnCreateWindowClosed(const TSharedRef<SWindow>& Window);

    TSharedPtr<FElementLibraryPresenter> Presenter;
    bool bPreviewRefreshRequested{false};
    bool bDetailsOpen{false};

    TSharedPtr<IDetailsView> DetailsView;
    TSharedPtr<SDungeonAssetBrowser<FDungeonElementListItem>> Browser;
    TSharedPtr<FAssetThumbnailPool> ThumbnailPool;
    TSharedPtr<SEditableTextBox> NameEditor;
    TSharedPtr<SBox> PreviewHost;
    TSharedPtr<SDungeonElementViewport> Preview;
    TWeakPtr<SWindow> CreateWindow;
    TAttribute<bool> CanPlaceElements;
    FElementAction OnElementSelected;
    FElementAction OnElementClicked;
};
