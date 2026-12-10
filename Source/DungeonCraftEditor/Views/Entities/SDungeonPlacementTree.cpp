#include "Views/Entities/SDungeonPlacementTree.h"

#include "Element/DungeonElement.h"
#include "Services/DungeonAssetMetadata.h"
#include "Presenters/Entities/EntityPresenter.h"
#include "Entity/DungeonEntity.h"
#include "DragAndDrop/DecoratedDragDropOp.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Styling/AppStyle.h"
#include "Shared/Widgets/DungeonElementTagStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SInlineEditableTextBlock.h"

class FPlacementGroupDragDropOp final : public FDecoratedDragDropOp
{
public:
    DRAG_DROP_OPERATOR_TYPE(FPlacementGroupDragDropOp, FDecoratedDragDropOp)

    TWeakPtr<SDungeonPlacementTree> Source;
    TArray<int32> Indices;
    uint32 Revision{0};
};

void SDungeonPlacementTree::Construct(const FArguments& InArgs)
{
    OnSelectionChanged = InArgs._OnSelectionChanged;
    Presenter = InArgs._Presenter;
    OnDelete = InArgs._OnDelete;
    OnDuplicate = InArgs._OnDuplicate;
    OnFocus = InArgs._OnFocus;
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SNew(STextBlock).Font(FAppStyle::GetFontStyle("BoldFont"))
            .Text_Lambda([this] { return FText::Format(FText::FromString(TEXT("Placed Elements ({0})")),
            FText::AsNumber(Entity.Get() ? Entity.Get()->GetPlacements(PartIndex).Num() : 0)); }) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [
            SNew(SHorizontalBox).IsEnabled_Lambda([this] { return Entity.Get() != nullptr; })
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Place in"))) ]
            + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 4, 0)
            [ SNew(SComboButton).OnGetMenuContent(this, &SDungeonPlacementTree::MakeGroupMenu)
                .ButtonContent()[ SNew(STextBlock).Text_Lambda([this] { return Presenter->GetGroup().IsNone()
                    ? FText::FromString(TEXT("Ungrouped")) : FText::FromName(Presenter->GetGroup()); }) ] ]
            + SHorizontalBox::Slot().AutoWidth()
            [ SNew(SComboButton).ComboButtonStyle(FAppStyle::Get(), "SimpleComboButtonWithIcon")
                .ToolTipText(FText::FromString(TEXT("Manage groups")))
                .OnGetMenuContent(this, &SDungeonPlacementTree::MakeManageMenu)
                .ButtonContent()[ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Settings")) ] ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4))
            + SWrapBox::Slot().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
            [ SNew(STextBlock).Text_Lambda([this] { return FText::Format(FText::FromString(TEXT("{0} selected")),
                FText::AsNumber(Selection.Num())); }) ]
            + SWrapBox::Slot().VAlign(VAlign_Center)
            [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
                .ToolTipText(FText::FromString(TEXT("Focus selected elements (F)")))
                .IsEnabled_Lambda([this] { return Entity.Get() && !Selection.IsEmpty(); })
                .OnClicked_Lambda([this] { OnFocus.ExecuteIfBound(); return FReply::Handled(); })
                [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.FrameActor")) ] ]
            + SWrapBox::Slot().VAlign(VAlign_Center)
            [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
                .ToolTipText(FText::FromString(TEXT("Duplicate selected elements (Ctrl+D)")))
                .IsEnabled_Lambda([this] { return Entity.Get() && !Selection.IsEmpty(); })
                .OnClicked_Lambda([this] { OnDuplicate.ExecuteIfBound(); return FReply::Handled(); })
                [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Duplicate")) ] ]
            + SWrapBox::Slot().VAlign(VAlign_Center)
            [ SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(6)
                .ToolTipText(FText::FromString(TEXT("Delete selected elements (Delete)")))
                .IsEnabled_Lambda([this] { return Entity.Get() && !Selection.IsEmpty(); })
                .OnClicked_Lambda([this] { OnDelete.ExecuteIfBound(); return FReply::Handled(); })
                [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Delete")) ] ]
            + SWrapBox::Slot().VAlign(VAlign_Center).Padding(8, 0, 0, 0)
            [ SNew(SButton).Text(FText::FromString(TEXT("Move to Group")))
                .ToolTipText_Lambda([this] { return FText::Format(FText::FromString(TEXT("Move selected elements to {0}.")),
                    Presenter->GetGroup().IsNone() ? FText::FromString(TEXT("Ungrouped")) : FText::FromName(Presenter->GetGroup())); })
                .IsEnabled_Lambda([this] { return Entity.Get() && !Selection.IsEmpty(); })
                .OnClicked(this, &SDungeonPlacementTree::AssignGroup) ] ]
        + SVerticalBox::Slot().FillHeight(1)
        [
            SAssignNew(Tree, STreeView<TSharedPtr<FDungeonPlacementTreeItem>>)
            .TreeItemsSource(&Roots).SelectionMode(ESelectionMode::Multi)
            .OnGenerateRow(this, &SDungeonPlacementTree::MakeRow)
            .OnGetChildren(this, &SDungeonPlacementTree::GetItemChildren)
            .OnSelectionChanged(this, &SDungeonPlacementTree::OnSelected)
            .OnMouseButtonDoubleClick(this, &SDungeonPlacementTree::OnDoubleClicked)
            .OnKeyDownHandler_Lambda([this](const FGeometry&, const FKeyEvent& Event)
            {
                if (Event.GetKey() == EKeys::Delete) { OnDelete.ExecuteIfBound(); return FReply::Handled(); }
                if (Event.IsControlDown() && Event.GetKey() == EKeys::D) { OnDuplicate.ExecuteIfBound(); return FReply::Handled(); }
                if (Event.GetKey() == EKeys::F && !Event.IsControlDown() && !Event.IsAltDown() && !Event.IsShiftDown())
                {
                    OnFocus.ExecuteIfBound();
                    return FReply::Handled();
                }
                return FReply::Unhandled();
            })
        ]
    ];
}

void SDungeonPlacementTree::SetEntity(UDungeonEntity* NewEntity, int32 Part)
{
    Selection.Reset();
    if (Entity.Get() == NewEntity && PartIndex == Part) { Refresh(); return; }
    Entity = NewEntity;
    PartIndex = Part;
    Roots.Reset();
    Placements.Reset();
    Tree->ClearExpandedItems();
    Refresh();
}

void SDungeonPlacementTree::Refresh()
{
    ++TreeRevision;
    TGuardValue<bool> Guard(bUpdatingSelection, true);
    TMap<FName, TSharedPtr<FDungeonPlacementTreeItem>> Previous;
    for (const auto& Root : Roots) { Previous.Add(Root->GroupName, Root); Root->Children.Reset(); }
    Roots.Reset();
    TMap<FName, TSharedPtr<FDungeonPlacementTreeItem>> Groups;
    const auto AddGroup = [this, &Previous, &Groups](FName Name)
    {
        if (Groups.Contains(Name)) { return; }
        auto Item = Previous.FindRef(Name);
        if (!Item)
        {
            Item = MakeShared<FDungeonPlacementTreeItem>();
            Item->GroupName = Name;
            Tree->SetItemExpansion(Item, true);
        }
        Groups.Add(Name, Item);
        Roots.Add(Item);
    };
    AddGroup(NAME_None);
    const int32 Count = Entity.Get() ? Entity.Get()->GetPlacements(PartIndex).Num() : 0;
    Placements.SetNum(Count);
    if (Entity.Get())
    {
        for (FName Name : Entity.Get()->GetPlacementGroups(PartIndex)) { AddGroup(Name); }
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FName GroupName = Entity.Get()->GetPlacements(PartIndex)[Index].GroupName;
            AddGroup(GroupName);
            if (!Placements[Index]) { Placements[Index] = MakeShared<FDungeonPlacementTreeItem>(); }
            Placements[Index]->PlacementIndex = Index;
            Placements[Index]->GroupName = GroupName;
            Groups[GroupName]->Children.Add(Placements[Index]);
        }
    }
    Tree->RequestTreeRefresh();
    // Drop expanded-state references to removed groups. Keep the remaining rows.
    for (const auto& Pair : Previous)
    {
        if (!Groups.Contains(Pair.Key)) { Tree->SetItemExpansion(Pair.Value, false); }
    }
    const TArray<int32> PreviousSelection = Selection;
    SetSelection(PreviousSelection);
}

void SDungeonPlacementTree::SetSelection(const TArray<int32>& Indices, bool bScroll)
{
    TGuardValue<bool> Guard(bUpdatingSelection, true);
    Selection = Indices;
    Selection.RemoveAll([this](int32 Index) { return !Placements.IsValidIndex(Index); });
    Tree->ClearSelection();
    for (int32 Index : Selection) { Tree->SetItemSelection(Placements[Index], true); }
    if (bScroll && !Selection.IsEmpty())
    {
        const auto Item = Placements[Selection.Last()];
        for (const auto& Root : Roots)
        {
            if (Root->GroupName == Item->GroupName) { Tree->SetItemExpansion(Root, true); break; }
        }
        Tree->RequestScrollIntoView(Item);
    }
}

TSharedRef<ITableRow> SDungeonPlacementTree::MakeRow(TSharedPtr<FDungeonPlacementTreeItem> Item, const TSharedRef<STableViewBase>& Owner)
{
    if (Item->PlacementIndex == INDEX_NONE)
    {
        const FName GroupName = Item->GroupName;
        const TSharedRef<SInlineEditableTextBlock> GroupLabel = SNew(SInlineEditableTextBlock)
            .Text_Lambda([Item]
            {
                return Item->GroupName.IsNone() ? FText::FromString(TEXT("Ungrouped")) : FText::FromName(Item->GroupName);
            })
            .ToolTipText(FText::FromString(TEXT("Double-click to select all elements in this group")))
            .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
            .DelayedLeftClickEntersEditMode(false)
            .IsReadOnly(GroupName.IsNone())
            .IsSelected_Lambda([this, Item] { return Presenter->GetGroup() == Item->GroupName; })
            .OnVerifyTextChanged_Lambda([this, Item](const FText& Text, FText& Error)
            {
                return VerifyGroupName(Text, Error, Item->GroupName);
            })
            .OnTextCommitted_Lambda([this, Item](const FText& Text, ETextCommit::Type CommitType)
            {
                CommitGroupName(Text, CommitType, Item->GroupName);
            });
        return SNew(STableRow<TSharedPtr<FDungeonPlacementTreeItem>>, Owner).Padding(5)
            .OnCanAcceptDrop(this, &SDungeonPlacementTree::CanDropInGroup)
            .OnAcceptDrop(this, &SDungeonPlacementTree::DropInGroup)
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                [ GroupLabel ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f)
                [ SNew(STextBlock).Text_Lambda([Item] { return FText::Format(FText::FromString(TEXT("({0})")),
                    FText::AsNumber(Item->Children.Num())); }) ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(2.0f)
                    .Visibility(GroupName.IsNone() ? EVisibility::Collapsed : EVisibility::Visible)
                    .ToolTipText(FText::FromString(TEXT("Rename Group")))
                    .ClickMethod(EButtonClickMethod::MouseDown)
                    .OnClicked_Lambda([GroupLabel] { GroupLabel->EnterEditingMode(); return FReply::Handled(); })
                    [ SNew(SImage).Image(FAppStyle::GetBrush("Icons.Edit")) ]
                ] ];
    }
    const auto GetTypeTag = [this, Item]
    {
        const UDungeonEntity* Layout = Entity.Get();
        return Layout && Layout->GetPlacements(PartIndex).IsValidIndex(Item->PlacementIndex)
            ? Layout->GetPlacements(PartIndex)[Item->PlacementIndex].GetTypeTag() : FGameplayTag();
    };
    return SNew(STableRow<TSharedPtr<FDungeonPlacementTreeItem>>, Owner).Padding(5)
        .OnDragDetected(this, &SDungeonPlacementTree::DragPlacement, Item)
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)
            [ SNew(STextBlock).Text(this, &SDungeonPlacementTree::GetItemName, Item) ]
            + SHorizontalBox::Slot().AutoWidth().Padding(8, 0)
            [ SNew(STextBlock).Visibility(EVisibility::HitTestInvisible)
                .Text_Lambda([GetTypeTag] { return FDungeonElementTagStyle::GetLabel(GetTypeTag()); })
                .ColorAndOpacity_Lambda([GetTypeTag] { return FDungeonElementTagStyle::GetColor(GetTypeTag()); }) ] ];
}

FText SDungeonPlacementTree::GetItemName(TSharedPtr<FDungeonPlacementTreeItem> Item) const
{
    if (!Entity.Get() || !Entity.Get()->GetPlacements(PartIndex).IsValidIndex(Item->PlacementIndex)) { return FText::GetEmpty(); }
    const UDungeonElement* Element = Entity.Get()->GetPlacements(PartIndex)[Item->PlacementIndex].Element;
    const FText Name = IsValid(Element) ? FElementAssetMetadata::GetName(Element) : FText::FromString(TEXT("Missing Element"));
    return FText::Format(FText::FromString(TEXT("{0} · {1}")), Name, FText::AsNumber(Item->PlacementIndex + 1));
}

void SDungeonPlacementTree::GetItemChildren(TSharedPtr<FDungeonPlacementTreeItem> Item,
    TArray<TSharedPtr<FDungeonPlacementTreeItem>>& Children) const
{
    Children.Append(Item->Children);
}

void SDungeonPlacementTree::OnSelected(TSharedPtr<FDungeonPlacementTreeItem> Item, ESelectInfo::Type SelectInfo)
{
    if (bUpdatingSelection) { return; }
    Selection.Reset();
    for (const auto& Selected : Tree->GetSelectedItems())
    {
        if (Selected->PlacementIndex != INDEX_NONE) { Selection.AddUnique(Selected->PlacementIndex); }
    }
    if (Item)
    {
        if (Item->PlacementIndex == INDEX_NONE) { SetActiveGroup(Item->GroupName); }
        else if (Selection.Contains(Item->PlacementIndex))
        {
            Selection.Remove(Item->PlacementIndex);
            Selection.Add(Item->PlacementIndex);
        }
    }
    OnSelectionChanged.ExecuteIfBound(Selection);
}

void SDungeonPlacementTree::OnDoubleClicked(TSharedPtr<FDungeonPlacementTreeItem> Item)
{
    if (!Item) { return; }
    if (Item->PlacementIndex != INDEX_NONE)
    {
        OnFocus.ExecuteIfBound();
        return;
    }

    SetActiveGroup(Item->GroupName);
    TArray<int32> Indices;
    Indices.Reserve(Item->Children.Num());
    for (const auto& Child : Item->Children) { Indices.Add(Child->PlacementIndex); }
    if (!Indices.IsEmpty()) { Tree->SetItemExpansion(Item, true); }
    OnSelectionChanged.ExecuteIfBound(Indices);
}

FReply SDungeonPlacementTree::DragPlacement(const FGeometry&, const FPointerEvent& Event, TSharedPtr<FDungeonPlacementTreeItem> Item)
{
    if (!Event.IsMouseButtonDown(EKeys::LeftMouseButton) || !Presenter->CanEditPlacements())
    {
        return FReply::Unhandled();
    }

    const auto Drag = MakeShared<FPlacementGroupDragDropOp>();
    Drag->Source = SharedThis(this);
    Drag->Revision = TreeRevision;
    Drag->Indices = Selection.Contains(Item->PlacementIndex) ? Selection : TArray<int32>{Item->PlacementIndex};
    const FText Description = Drag->Indices.Num() == 1 ? FText::FromString(TEXT("Move element"))
        : FText::Format(FText::FromString(TEXT("Move {0} elements")), FText::AsNumber(Drag->Indices.Num()));
    Drag->SetToolTip(Description, FAppStyle::GetBrush("Icons.DragHandle"));
    Drag->SetupDefaults();
    Drag->Construct();
    return FReply::Handled().BeginDragDrop(Drag);
}

TOptional<EItemDropZone> SDungeonPlacementTree::CanDropInGroup(
    const FDragDropEvent& Event, EItemDropZone, TSharedPtr<FDungeonPlacementTreeItem> Group) const
{
    const auto Drag = Event.GetOperationAs<FPlacementGroupDragDropOp>();
    // A tree refresh can change what a placement index refers to.
    if (!Drag || Drag->Source.Pin().Get() != this || Drag->Revision != TreeRevision || !Presenter->CanEditPlacements())
    {
        return {};
    }

    const bool bChangesGroup = Drag->Indices.ContainsByPredicate([this, Group](int32 Index)
    {
        return Placements.IsValidIndex(Index) && Placements[Index]->GroupName != Group->GroupName;
    });
    return bChangesGroup ? TOptional<EItemDropZone>(EItemDropZone::OntoItem) : TOptional<EItemDropZone>();
}

FReply SDungeonPlacementTree::DropInGroup(
    const FDragDropEvent& Event, EItemDropZone, TSharedPtr<FDungeonPlacementTreeItem> Group)
{
    const auto Drag = Event.GetOperationAs<FPlacementGroupDragDropOp>();
    if (!Presenter->AssignGroup(Drag->Indices, Group->GroupName)) { return FReply::Unhandled(); }
    Refresh();
    return FReply::Handled();
}

TSharedRef<SWidget> SDungeonPlacementTree::MakeGroupMenu()
{
    FMenuBuilder Menu(true, nullptr);
    for (const auto& Root : Roots)
    {
        const FName GroupName = Root->GroupName;
        Menu.AddMenuEntry(GroupName.IsNone() ? FText::FromString(TEXT("Ungrouped")) : FText::FromName(GroupName),
            FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateSP(this, &SDungeonPlacementTree::SetActiveGroup, GroupName)));
    }
    return Menu.MakeWidget();
}

TSharedRef<SWidget> SDungeonPlacementTree::MakeManageMenu()
{
    return SNew(SBox).WidthOverride(230).Padding(8)
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
        [ SAssignNew(GroupNameEditor, SEditableTextBox).HintText(FText::FromString(TEXT("Group Name")))
            .Text(Presenter->GetGroup().IsNone() ? FText::GetEmpty() : FText::FromName(Presenter->GetGroup())) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SButton).Text(FText::FromString(TEXT("New Group"))).OnClicked(this, &SDungeonPlacementTree::EditGroup, false) ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4)
        [ SNew(SButton).Text(FText::FromString(TEXT("Rename Current Group"))).IsEnabled_Lambda([this] { return !Presenter->GetGroup().IsNone(); })
            .OnClicked(this, &SDungeonPlacementTree::EditGroup, true) ]
        + SVerticalBox::Slot().AutoHeight()
        [ SNew(SButton).Text(FText::FromString(TEXT("Remove Current Group"))).IsEnabled_Lambda([this] { return !Presenter->GetGroup().IsNone(); })
            .ToolTipText(FText::FromString(TEXT("Keep the elements and move them to Ungrouped."))).OnClicked(this, &SDungeonPlacementTree::RemoveGroup) ]
    ];
}

void SDungeonPlacementTree::SetActiveGroup(FName GroupName)
{
    Presenter->SetGroup(GroupName);
}

FReply SDungeonPlacementTree::EditGroup(bool bRename)
{
    if (!Entity.Get() || !GroupNameEditor || (bRename && Presenter->GetGroup().IsNone())) { return FReply::Handled(); }
    const FString Name = GroupNameEditor->GetText().ToString().TrimStartAndEnd();
    FText Error;
    if (!Presenter->ValidateGroupName(Name, bRename, Presenter->GetGroup(), Error))
    {
        GroupNameEditor->SetError(Error);
        return FReply::Handled();
    }
    const FName NewGroup(*Name);
    if (bRename && NewGroup == Presenter->GetGroup()) { return FReply::Handled(); }
    if (ApplyGroupName(NewGroup, bRename, Presenter->GetGroup())) { FSlateApplication::Get().DismissAllMenus(); }
    return FReply::Handled();
}

bool SDungeonPlacementTree::VerifyGroupName(const FText& Text, FText& Error, FName OldGroup) const
{
    return Presenter->ValidateGroupName(Text.ToString().TrimStartAndEnd(), true, OldGroup, Error);
}

void SDungeonPlacementTree::CommitGroupName(const FText& Text, ETextCommit::Type CommitType, FName OldGroup)
{
    if (CommitType == ETextCommit::OnCleared) { return; }
    FText Error;
    if (!VerifyGroupName(Text, Error, OldGroup)) { return; }
    const FName NewGroup(*Text.ToString().TrimStartAndEnd());
    if (NewGroup != OldGroup) { ApplyGroupName(NewGroup, true, OldGroup); }
}

bool SDungeonPlacementTree::ApplyGroupName(FName NewGroup, bool bRename, FName OldGroup)
{
    FText Error;
    if (!Presenter->EditGroup(NewGroup, bRename, OldGroup, Error))
    {
        if (GroupNameEditor) { GroupNameEditor->SetError(Error); }
        return false;
    }
    if (bRename && !OldGroup.IsNone())
    {
        const auto* Root = Roots.FindByPredicate([OldGroup](const auto& Item) { return Item->GroupName == OldGroup; });
        if (Root) { (*Root)->GroupName = NewGroup; }
    }
    Refresh();
    return true;
}

FReply SDungeonPlacementTree::RemoveGroup()
{
    if (!Presenter->RemoveGroup()) { return FReply::Handled(); }
    Refresh();
    FSlateApplication::Get().DismissAllMenus();
    return FReply::Handled();
}

FReply SDungeonPlacementTree::AssignGroup()
{
    const TArray<int32> Indices = Selection;
    if (!Presenter->AssignGroup(Indices, Presenter->GetGroup())) { return FReply::Handled(); }
    Refresh();
    return FReply::Handled();
}
