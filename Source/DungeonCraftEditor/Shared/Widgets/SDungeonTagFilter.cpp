#include "Shared/Widgets/SDungeonTagFilter.h"

#include "SGameplayTagPicker.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonTagFilter::Construct(const FArguments& InArgs)
{
    SettingsName = InArgs._SettingsName;
    RootTag = InArgs._RootTag;
    OnChanged = InArgs._OnChanged;
    ChildSlot
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()
        [
            SAssignNew(MenuButton, SComboButton)
            .OnGetMenuContent(this, &SDungeonTagFilter::MakeMenu)
            .ToolTipText(FText::FromString(TEXT("Matches any selected tag")))
            .ButtonContent()[ SNew(STextBlock).Text(FText::FromString(TEXT("Select Tags"))) ]
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
        [
            SAssignNew(TagButtons, SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4))
            .Visibility_Lambda([this] { return SelectedTags.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
        ]
    ];
}

void SDungeonTagFilter::SetSelectedTags(const FGameplayTagContainer& InTags)
{
    const FGameplayTagContainer ScopedTags = InTags.Filter(FGameplayTagContainer(RootTag));
    if (SelectedTags == ScopedTags)
    {
        return;
    }
    SelectedTags = ScopedTags;
    UpdateTagButtons();
    OnChanged.ExecuteIfBound();
}

TSharedRef<SWidget> SDungeonTagFilter::MakeMenu()
{
    TagPicker = SNew(SGameplayTagPicker)
        .SettingsName(SettingsName)
        .Filter(RootTag.ToString())
        .MultiSelect(true)
        .GameplayTagPickerMode(EGameplayTagPickerMode::SelectionMode)
        .MaxHeight(360.0f)
        .TagContainers(TArray<FGameplayTagContainer>{ SelectedTags })
        .OnTagChanged(this, &SDungeonTagFilter::OnTagsChanged);

    MenuButton->SetMenuContentWidgetToFocus(TagPicker->GetWidgetToFocusOnOpen());
    return SNew(SBox).WidthOverride(340.0f)
    [
        TagPicker.ToSharedRef()
    ];
}

void SDungeonTagFilter::UpdateTagButtons()
{
    if (TagPicker.IsValid())
    {
        const TArray<FGameplayTagContainer> TagContainers = { SelectedTags };
        TagPicker->SetTagContainers(TagContainers);
    }

    TArray<FGameplayTag> Tags = SelectedTags.GetGameplayTagArray();
    Tags.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });
    TagButtons->ClearChildren();
    for (const FGameplayTag& FilterTag : Tags)
    {
        TagButtons->AddSlot()
        [
            SNew(SBorder)
            .BorderImage(FAppStyle::GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.025f, 0.25f, 0.65f))
            .Padding(0.0f)
            [
                SNew(SOverlay)
                + SOverlay::Slot().Padding(8, 5, 24, 5)
                [
                    SNew(STextBlock)
                    .Text(FText::FromName(FilterTag.GetTagName()))
                    .ColorAndOpacity(FLinearColor::White)
                ]
                + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(1.0f)
                [
                    SNew(SButton)
                    .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                    .ContentPadding(FMargin(4, 0))
                    .ToolTipText(FText::Format(FText::FromString(TEXT("Remove {0}")), FText::FromName(FilterTag.GetTagName())))
                    .OnClicked(this, &SDungeonTagFilter::RemoveTag, FilterTag)
                    [
                        SNew(STextBlock)
                        .Text(FText::FromString(TEXT("×")))
                        .Font(FAppStyle::GetFontStyle("SmallFont"))
                        .ColorAndOpacity(FLinearColor::White)
                    ]
                ]
            ]
        ];
    }
}

FReply SDungeonTagFilter::RemoveTag(FGameplayTag FilterTag)
{
    FGameplayTagContainer Remaining = SelectedTags;
    Remaining.RemoveTag(FilterTag);
    SetSelectedTags(Remaining);
    return FReply::Handled();
}

void SDungeonTagFilter::OnTagsChanged(const TArray<FGameplayTagContainer>& Containers)
{
    SetSelectedTags(Containers.IsEmpty() ? FGameplayTagContainer() : Containers[0]);
}
