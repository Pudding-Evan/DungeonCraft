#pragma once

#include "GameplayTagContainer.h"

struct FDungeonAssetFilter
{
    FString Search;
    FGameplayTagContainer Tags;

    void SetSearch(const FString& Text)
    {
        Search = Text.TrimStartAndEnd();
        Search.ParseIntoArrayWS(Words);
    }

    bool MatchesSearch(const FText& Name, const FGameplayTagContainer& ItemTags) const
    {
        if (Words.IsEmpty()) { return true; }
        const FString Text = Name.ToString() + TEXT(" ") + ItemTags.ToStringSimple();
        for (const FString& Word : Words) { if (!Text.Contains(Word)) { return false; } }
        return true;
    }

    bool Matches(const FText& Name, const FGameplayTagContainer& ItemTags) const
    {
        return (Tags.IsEmpty() || ItemTags.HasAny(Tags)) && MatchesSearch(Name, ItemTags);
    }

    template <typename ItemType>
    TArray<TSharedPtr<ItemType>> FilterItems(const TArray<TSharedPtr<ItemType>>& Items) const
    {
        return Items.FilterByPredicate([this](const auto& Item) { return Matches(Item->Name, Item->Tags); });
    }

private:
    TArray<FString> Words;
};
