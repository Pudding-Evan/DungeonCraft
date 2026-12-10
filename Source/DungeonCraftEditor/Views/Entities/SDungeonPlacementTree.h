#pragma once

#include "Models/Entities/EntityPageItems.h"
#include "Views/Entities/Viewport/EntityViewportActions.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/STreeView.h"

class FEntityPresenter;
class UDungeonEntity;
class SEditableTextBox;

// Manages the group UI. Placement transforms stay relative to the entity origin.
class SDungeonPlacementTree : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonPlacementTree) {}
        SLATE_EVENT(FOnDungeonPlacementSelectionChanged, OnSelectionChanged)
        SLATE_ARGUMENT(TSharedPtr<FEntityPresenter>, Presenter)
        SLATE_EVENT(FSimpleDelegate, OnDelete)
        SLATE_EVENT(FSimpleDelegate, OnDuplicate)
        SLATE_EVENT(FSimpleDelegate, OnFocus)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void SetEntity(UDungeonEntity* NewEntity, int32 Part = INDEX_NONE);
    void Refresh();
    void SetSelection(const TArray<int32>& Indices, bool bScroll = false);

private:
    TSharedRef<ITableRow> MakeRow(TSharedPtr<FDungeonPlacementTreeItem> Item, const TSharedRef<STableViewBase>& Owner);
    void GetItemChildren(TSharedPtr<FDungeonPlacementTreeItem> Item, TArray<TSharedPtr<FDungeonPlacementTreeItem>>& Children) const;
    void OnSelected(TSharedPtr<FDungeonPlacementTreeItem> Item, ESelectInfo::Type SelectInfo);
    void OnDoubleClicked(TSharedPtr<FDungeonPlacementTreeItem> Item);
    FReply DragPlacement(const FGeometry& Geometry, const FPointerEvent& Event, TSharedPtr<FDungeonPlacementTreeItem> Item);
    TOptional<EItemDropZone> CanDropInGroup(const FDragDropEvent& Event, EItemDropZone Zone, TSharedPtr<FDungeonPlacementTreeItem> Group) const;
    FReply DropInGroup(const FDragDropEvent& Event, EItemDropZone Zone, TSharedPtr<FDungeonPlacementTreeItem> Group);
    TSharedRef<SWidget> MakeGroupMenu();
    TSharedRef<SWidget> MakeManageMenu();
    FText GetItemName(TSharedPtr<FDungeonPlacementTreeItem> Item) const;
    void SetActiveGroup(FName GroupName);
    FReply EditGroup(bool bRename);
    bool VerifyGroupName(const FText& Text, FText& Error, FName OldGroup) const;
    void CommitGroupName(const FText& Text, ETextCommit::Type CommitType, FName OldGroup);
    bool ApplyGroupName(FName NewGroup, bool bRename, FName OldGroup);
    FReply RemoveGroup();
    FReply AssignGroup();

    TWeakObjectPtr<UDungeonEntity> Entity;
    int32 PartIndex{INDEX_NONE};
    TSharedPtr<FEntityPresenter> Presenter;
    TArray<int32> Selection;
    TArray<TSharedPtr<FDungeonPlacementTreeItem>> Roots;
    TArray<TSharedPtr<FDungeonPlacementTreeItem>> Placements;
    TSharedPtr<STreeView<TSharedPtr<FDungeonPlacementTreeItem>>> Tree;
    TSharedPtr<SEditableTextBox> GroupNameEditor;
    uint32 TreeRevision{0};
    bool bUpdatingSelection{false};
    FOnDungeonPlacementSelectionChanged OnSelectionChanged;
    FSimpleDelegate OnDelete, OnDuplicate, OnFocus;
};
