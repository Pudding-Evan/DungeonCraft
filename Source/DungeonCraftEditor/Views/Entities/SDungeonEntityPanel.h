#pragma once

#include "Models/Entities/EntityPageItems.h"
#include "Presenters/Entities/EntityPresenter.h"
#include "Widgets/SCompoundWidget.h"
#include "Shared/Widgets/SDungeonAssetBrowser.h"

class SDungeonEntitySettings;
class SEditableTextBox;
class SMenuAnchor;
class SDungeonEntityViewport;
class SDungeonPlacementTree;
class SDungeonPlacementDetails;
class SWindow;

class SDungeonEntityPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonEntityPanel) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& InArgs);
    virtual ~SDungeonEntityPanel() override;
    virtual void Tick(const FGeometry& Geometry, double CurrentTime, float DeltaTime) override;
    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    void CancelInteraction();
    void OpenEntity(UDungeonEntity* Entity);
    void OpenElementLibrary(const FSoftObjectPath& Asset = {});

private:
    TSharedRef<SWidget> MakeBrowser();
    TSharedRef<SWidget> MakeInspector();
    TSharedRef<SWidget> MakeElementLibraryButton();
    TSharedPtr<SWidget> MakeEntityMenu();
    TSharedRef<ITableRow> MakeEntityRow(TSharedPtr<FDungeonEntityAssetItem> Item, const TSharedRef<STableViewBase>& Owner, bool bIcons);
    void FilterEntities();
    void ShowEntity(bool bKeepView);
    void RefreshInspector();
    void RefreshName();
    void RefreshPreview(bool bForce);
    void UpdatePlacementSelection(bool bScroll);
    void SetPlacementSelection(const TArray<int32>& Indices);
    FText GetStatusText() const;
    bool HasEntity() const;

    FReply OnNewEntity();
    TSharedRef<SWidget> MakeRoomModeMenu();
    void CreateEntity(EDungeonRoomMode RoomMode);
    FReply ToggleElementLibrary();
    void SaveEntity();
    void OnNameCommitted(const FText& Text, ETextCommit::Type CommitType);
    void CommitName(const FText& Text, bool bSaveAfterRename);
    void OnEntitySelected(TSharedPtr<FDungeonEntityAssetItem> Item, ESelectInfo::Type SelectInfo);

    FGameplayTag NewEntityTag;
    TSharedRef<FEntityPresenter> Presenter{MakeShared<FEntityPresenter>()};
    TSharedPtr<SDungeonAssetBrowser<FDungeonEntityAssetItem>> EntityBrowser;
    TSharedPtr<SDungeonPlacementTree> PlacementTree;
    TSharedPtr<SDungeonEntityViewport> Preview;
    TSharedPtr<SDungeonEntitySettings> SettingsPanel;
    TSharedPtr<SDungeonPlacementDetails> PlacementDetails;
    TSharedPtr<SEditableTextBox> NewNameEditor;
    TSharedPtr<SMenuAnchor> RoomModeMenu;
    TSharedPtr<SEditableTextBox> NameEditor;
    TWeakPtr<SWindow> ElementLibraryWindow;
    bool bCommittingName{false};
    bool bUpdatingSelection{false};
    bool bPlacementDetailsPending{false};
};
