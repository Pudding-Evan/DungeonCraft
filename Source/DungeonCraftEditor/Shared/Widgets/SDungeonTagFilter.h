#pragma once

#include "GameplayTagContainer.h"
#include "Widgets/SCompoundWidget.h"

class SComboButton;
class SGameplayTagPicker;
class SWrapBox;

// Select multiple tags and remove them with their buttons. No selected tags means show all items.
class SDungeonTagFilter : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonTagFilter) {}
        SLATE_ARGUMENT(FString, SettingsName)
        SLATE_ARGUMENT(FGameplayTag, RootTag)
        SLATE_EVENT(FSimpleDelegate, OnChanged)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    const FGameplayTagContainer& GetSelectedTags() const { return SelectedTags; }
    void SetSelectedTags(const FGameplayTagContainer& InTags);

private:
    TSharedRef<SWidget> MakeMenu();
    void UpdateTagButtons();
    FReply RemoveTag(FGameplayTag FilterTag);
    void OnTagsChanged(const TArray<FGameplayTagContainer>& Containers);

    FString SettingsName;
    FGameplayTag RootTag;
    FGameplayTagContainer SelectedTags;
    FSimpleDelegate OnChanged;
    TSharedPtr<SComboButton> MenuButton;
    TSharedPtr<SGameplayTagPicker> TagPicker;
    TSharedPtr<SWrapBox> TagButtons;
};
