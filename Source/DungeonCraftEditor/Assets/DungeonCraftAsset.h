#pragma once

#include "AssetDefinition.h"
#include "ContentBrowserFrontEndFilterExtension.h"
#include "DungeonCraftAsset.generated.h"

UCLASS(Abstract)
class UDungeonCraftAsset : public UAssetDefinition
{
    GENERATED_BODY()

public:
    static bool IsManaged(const FAssetData& Asset);
    virtual FAssetSupportResponse CanRename(const FAssetData& InAsset) const override final;
};

UCLASS()
class UDungeonEntityAsset : public UDungeonCraftAsset
{
    GENERATED_BODY()

public:
    virtual FText GetAssetDisplayName() const override;
    virtual FLinearColor GetAssetColor() const override;
    virtual TSoftClassPtr<UObject> GetAssetClass() const override;

    virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};

UCLASS()
class UDungeonDefinitionAsset : public UDungeonCraftAsset
{
    GENERATED_BODY()

public:
    virtual FText GetAssetDisplayName() const override;
    virtual FLinearColor GetAssetColor() const override;
    virtual TSoftClassPtr<UObject> GetAssetClass() const override;
    virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};

UCLASS()
class UDungeonElementAsset : public UDungeonCraftAsset
{
    GENERATED_BODY()

public:
    virtual FText GetAssetDisplayName() const override;
    virtual FLinearColor GetAssetColor() const override;
    virtual TSoftClassPtr<UObject> GetAssetClass() const override;
    virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};

UCLASS()
class UDungeonCraftBrowserFilterExtension : public UContentBrowserFrontEndFilterExtension
{
    GENERATED_BODY()

public:
    virtual void AddFrontEndFilterExtensions(TSharedPtr<FFrontendFilterCategory> DefaultCategory,
        TArray<TSharedRef<FFrontendFilter>>& Filters) const override;
};
