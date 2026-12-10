#include "Assets/DungeonCraftAsset.h"

#include "AssetDefinitionRegistry.h"
#include "ContentBrowserDataFilter.h"
#include "ContentBrowserItem.h"
#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "Generation/DungeonDefinition.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SDungeonCraftEditor.h"

bool UDungeonCraftAsset::IsManaged(const FAssetData& Asset)
{
    const UAssetDefinition* Definition = UAssetDefinitionRegistry::Get()->GetAssetDefinitionForAsset(Asset);
    return Definition && Definition->IsA<UDungeonCraftAsset>();
}

FAssetSupportResponse UDungeonCraftAsset::CanRename(const FAssetData& InAsset) const
{
    if (InAsset.IsInstanceOf<UDungeonEntity>())
    {
        return FAssetSupportResponse::Error(FText::FromString(TEXT("Rename this entity on the Entities page in DungeonCraft.")));
    }
    return FAssetSupportResponse::Error(FText::FromString(TEXT("DungeonCraft manages this data asset's filename.")));
}

class FDungeonCraftBrowserFilter final : public FFrontendFilter
{
public:
    using FFrontendFilter::FFrontendFilter;

    virtual FString GetName() const override { return TEXT("ShowDungeonCraftData"); }
    virtual FText GetDisplayName() const override { return FText::FromString(TEXT("Show DungeonCraft Data")); }
    virtual FText GetToolTipText() const override { return FText::FromString(TEXT("Show DungeonCraft elements, entities and dungeon definitions in the Content Browser.")); }
    virtual bool IsInverseFilter() const override { return true; }
    virtual void SetCurrentFilter(TArrayView<const FName> SourcePaths, const FContentBrowserDataFilter& Filter) override
    {
        // The full Content Browser includes miscellaneous items. Reference pickers request assets only.
        bBrowsingContent = EnumHasAnyFlags(Filter.ItemCategoryFilter, EContentBrowserItemCategoryFilter::IncludeMisc);
    }
    virtual bool PassesFilter(FAssetFilterType Item) const override
    {
        FAssetData Asset;
        return !bBrowsingContent || !Item.IsFile() || !Item.Legacy_TryGetAssetData(Asset) || !UDungeonCraftAsset::IsManaged(Asset);
    }

private:
    bool bBrowsingContent{false};
};

void UDungeonCraftBrowserFilterExtension::AddFrontEndFilterExtensions(TSharedPtr<FFrontendFilterCategory> DefaultCategory,
    TArray<TSharedRef<FFrontendFilter>>& Filters) const
{
    Filters.Add(MakeShared<FDungeonCraftBrowserFilter>(MoveTemp(DefaultCategory)));
}

FText UDungeonEntityAsset::GetAssetDisplayName() const
{
    return FText::FromString(TEXT("Dungeon Entity"));
}

FLinearColor UDungeonEntityAsset::GetAssetColor() const
{
    return FLinearColor(FColor(201, 29, 85));
}

TSoftClassPtr<UObject> UDungeonEntityAsset::GetAssetClass() const
{
    return UDungeonEntity::StaticClass();
}

EAssetCommandResult UDungeonEntityAsset::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
    TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("DungeonCraft")));
    if (Tab.IsValid())
    {
        const TArray<UDungeonEntity*> Entities = OpenArgs.LoadObjects<UDungeonEntity>();
        StaticCastSharedRef<SDungeonCraftEditor>(Tab->GetContent())->OpenEntitiesTab(Entities.IsEmpty() ? nullptr : Entities[0]);
    }
    return EAssetCommandResult::Handled;
}

FText UDungeonDefinitionAsset::GetAssetDisplayName() const
{
    return FText::FromString(TEXT("Dungeon"));
}

FLinearColor UDungeonDefinitionAsset::GetAssetColor() const
{
    return FLinearColor(FColor(72, 154, 174));
}

TSoftClassPtr<UObject> UDungeonDefinitionAsset::GetAssetClass() const
{
    return UDungeonDefinition::StaticClass();
}

EAssetCommandResult UDungeonDefinitionAsset::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
    const TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("DungeonCraft")));
    if (Tab)
    {
        StaticCastSharedRef<SDungeonCraftEditor>(Tab->GetContent())->OpenDungeonTab();
    }
    return EAssetCommandResult::Handled;
}

FText UDungeonElementAsset::GetAssetDisplayName() const
{
    return FText::FromString(TEXT("Dungeon Element"));
}

FLinearColor UDungeonElementAsset::GetAssetColor() const
{
    return FLinearColor(FColor(201, 29, 85));
}

TSoftClassPtr<UObject> UDungeonElementAsset::GetAssetClass() const
{
    return UDungeonElement::StaticClass();
}

EAssetCommandResult UDungeonElementAsset::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
    TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("DungeonCraft")));
    if (Tab.IsValid())
    {
        const FSoftObjectPath Asset = OpenArgs.Assets.IsEmpty() ? FSoftObjectPath() : OpenArgs.Assets[0].GetSoftObjectPath();
        StaticCastSharedRef<SDungeonCraftEditor>(Tab->GetContent())->OpenElementLibrary(Asset);
    }
    return EAssetCommandResult::Handled;
}
