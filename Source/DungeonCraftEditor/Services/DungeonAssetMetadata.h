#pragma once

#include "AssetRegistry/AssetData.h"
#include "GameplayTagContainer.h"
#include "UObject/Class.h"

// Loaded assets may have unsaved edits. Older packages can lack registry tags.
template <typename AssetType>
struct TDungeonAssetMetadata
{
    static FText DisplayName(const FText& Name, FName ObjectName)
    {
        FString Label = Name.ToString().TrimStartAndEnd();
        if (Label.IsEmpty()) { Label = ObjectName.ToString(); }
        else if (!Label.StartsWith(TEXT("DA_"))) { return Name; }
        Label.RemoveFromStart(TEXT("DA_"));
        return FText::FromString(FName::NameToDisplayString(Label, false));
    }

    static FText GetName(const AssetType* Object)
    {
        return IsValid(Object) ? DisplayName(Object->DisplayName, Object->GetFName()) : FText::GetEmpty();
    }

    static FText GetName(const FAssetData& Asset)
    {
        FText Name;
        const auto* Object = Cast<AssetType>(Asset.FastGetAsset());
        if (!Object && !Asset.GetTagValue(GET_MEMBER_NAME_CHECKED(AssetType, DisplayName), Name)) { Object = Cast<AssetType>(Asset.GetAsset()); }
        return Object ? GetName(Object) : DisplayName(Name, Asset.AssetName);
    }

    static FGameplayTagContainer GetTags(const FAssetData& Asset)
    {
        if (const auto* Object = Cast<AssetType>(Asset.FastGetAsset())) { return Object->Tags; }
        FString Text;
        FGameplayTagContainer Tags;
        if (Asset.GetTagValue(GET_MEMBER_NAME_CHECKED(AssetType, Tags), Text)) { Tags.FromExportString(Text); }
        else if (const auto* Object = Cast<AssetType>(Asset.GetAsset())) { Tags = Object->Tags; }
        return Tags;
    }

    template <typename Enum>
    static TOptional<Enum> GetEnum(const FAssetData& Asset, FName Name, Enum AssetType::* Field)
    {
        if (const auto* Object = Cast<AssetType>(Asset.FastGetAsset())) { return Object->*Field; }
        FString Text;
        if (Asset.GetTagValue(Name, Text))
        {
            const int64 Value = StaticEnum<Enum>()->GetValueByNameString(Text);
            if (Value != INDEX_NONE) { return static_cast<Enum>(Value); }
        }
        if (const auto* Object = Cast<AssetType>(Asset.GetAsset())) { return Object->*Field; }
        return {};
    }
};

class UDungeonEntity;
class UDungeonElement;
using FEntityAssetMetadata = TDungeonAssetMetadata<UDungeonEntity>;
using FElementAssetMetadata = TDungeonAssetMetadata<UDungeonElement>;
