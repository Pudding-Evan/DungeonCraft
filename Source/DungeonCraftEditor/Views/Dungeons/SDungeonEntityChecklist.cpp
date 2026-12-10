#include "Views/Dungeons/SDungeonEntityChecklist.h"

#include "Presenters/Dungeons/DungeonPresenter.h"
#include "Services/Entities/EntityAssetEditor.h"
#include "Shared/Widgets/DungeonAssetView.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

struct FDungeonCandidateTab
{
    EDungeonCandidateGroup Group;
    const TCHAR* Label;
};

static constexpr FDungeonCandidateTab DungeonCandidateTabs[] = {
    { EDungeonCandidateGroup::ManualRoom, TEXT("Manual Rooms") },
    { EDungeonCandidateGroup::ProceduralRoom, TEXT("Procedural Rooms") },
    { EDungeonCandidateGroup::Corridor, TEXT("Corridors") },
    { EDungeonCandidateGroup::Door, TEXT("Doors") },
    { EDungeonCandidateGroup::Unavailable, TEXT("Unavailable") }
};

void SDungeonEntityChecklist::Construct(const FArguments& Args)
{
    Presenter = Args._Presenter.ToSharedRef();
    OnEditEntity = Args._OnEditEntity;
    TSharedRef<SWrapBox> Groups = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
    for (const FDungeonCandidateTab& Tab : DungeonCandidateTabs)
    {
        const EDungeonCandidateGroup Group = Tab.Group;
        Groups->AddSlot()
        [ SNew(SCheckBox).Style(FAppStyle::Get(), "ToggleButtonCheckbox").Padding(FMargin(6, 4))
            .Visibility_Lambda([this, Group] { return Group != EDungeonCandidateGroup::Unavailable || Presenter->GetCandidates().ContainsByPredicate([Group](const auto& Item) { return Item->Group == Group; })
                ? EVisibility::Visible : EVisibility::Collapsed; })
            .IsChecked_Lambda([this, Group] { return ActiveGroup == Group ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
            .OnCheckStateChanged_Lambda([this, Group](ECheckBoxState) { ActiveGroup = Group; Filter(); })
            [ SNew(STextBlock).Text(this, &SDungeonEntityChecklist::GroupLabel, Group, Tab.Label) ] ];
    }
    ChildSlot
    [ SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4)[ Groups ]
        + SVerticalBox::Slot().FillHeight(1)
        [ SAssignNew(Browser, SDungeonAssetBrowser<FDungeonEntityAssetItem>)
            .Label(FText::FromString(TEXT("Generation candidates"))).SettingsName(TEXT("DungeonCraft.Candidates"))
            .RootTag(DungeonCraftTag_Entities).Icons(false).SelectionMode(ESelectionMode::None)
            .Error_Lambda([this] { return Presenter->GetFolderError(); })
            .OnMakeRow(this, &SDungeonEntityChecklist::MakeRow) ]
    ];
}

void SDungeonEntityChecklist::Refresh()
{
    if (ActiveGroup == EDungeonCandidateGroup::Unavailable && !Presenter->GetCandidates().ContainsByPredicate([](const auto& Item) { return Item->Group == EDungeonCandidateGroup::Unavailable; })) { ActiveGroup = EDungeonCandidateGroup::ManualRoom; }
    Filter();
}

void SDungeonEntityChecklist::Filter()
{
    Browser->SetItems(Presenter->GetCandidates().FilterByPredicate([this](const auto& Item) { return Item->Group == ActiveGroup; }));
}

FText SDungeonEntityChecklist::GroupLabel(EDungeonCandidateGroup Group, const TCHAR* Label) const
{
    int32 Selected = 0, Total = 0;
    for (const auto& Item : Presenter->GetCandidates())
    {
        if (Item->Group == Group) { ++Total; Selected += Presenter->IsIncluded(*Item) ? 1 : 0; }
    }
    return FText::Format(FText::FromString(TEXT("{0}  {1}/{2}")), FText::FromString(Label), Selected, Total);
}

bool SDungeonEntityChecklist::IsSearching() const { return Browser->IsSearching(); }

TSharedRef<ITableRow> SDungeonEntityChecklist::MakeRow(TSharedPtr<FDungeonEntityAssetItem> Item, const TSharedRef<STableViewBase>& Owner, bool bIcons)
{
    FEntityAssetEditor::PreparePreview(*Item);
    auto Toggle = SNew(SCheckBox)
        .IsEnabled_Lambda([this, Item] { return Presenter->HasDungeon() && (Presenter->IsIncluded(*Item) || Item->bCanInclude); })
        .IsChecked_Lambda([this, Item] { return Presenter->IsIncluded(*Item) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
        .OnCheckStateChanged_Lambda([this, Item](ECheckBoxState State) { Presenter->SetIncluded(*Item, State == ECheckBoxState::Checked); })
        [ FDungeonAssetView::Entity(Item, bIcons) ];
    auto Edit = SNew(SButton).Text(FText::FromString(TEXT("Edit"))).ContentPadding(FMargin(4, 1)).IsEnabled(Item->Asset.IsValid())
        .OnClicked_Lambda([this, Item]
        {
            if (auto* Entity = Presenter->LoadCandidate(*Item)) { OnEditEntity.ExecuteIfBound(Entity); }
            return FReply::Handled();
        });
    TSharedRef<SWidget> Body = SNullWidget::NullWidget;
    if (bIcons)
    {
        Body = SNew(SVerticalBox)
            + SVerticalBox::Slot().FillHeight(1)[ Toggle ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ Edit ];
    }
    else
    {
        Body = SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[ Toggle ]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Edit ];
    }
    return SNew(STableRow<TSharedPtr<FDungeonEntityAssetItem>>, Owner).Padding(3)
        .ToolTipText(Item->Error.IsEmpty() ? Item->Detail : Item->Error)[ Body ];
}
