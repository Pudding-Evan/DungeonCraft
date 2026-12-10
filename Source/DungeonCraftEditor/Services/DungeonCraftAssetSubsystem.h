#pragma once

#include "AssetRegistry/AssetData.h"
#include "EditorSubsystem.h"
#include "Models/Elements/ElementListItem.h"
#include "DungeonCraftAssetSubsystem.generated.h"

class UDungeonDefinition;
class UDungeonEntity;

struct FDungeonAssetList
{
    FString Directory;
    TArray<FAssetData> Assets;
    FText Error;
};

struct FDungeonAssetChange
{
    const FAssetData& Asset;
    const FString& OldPath;
    bool bAffectsDirectory;
    bool bRemoved;
};

UCLASS()
class DCE_API UDungeonCraftAssetSubsystem : public UEditorSubsystem
{
    GENERATED_BODY()

public:
    static UDungeonCraftAssetSubsystem& Get();
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    FDungeonElementLibrary FindElements(bool bRescan = false) const;
    FDungeonElementLibrary FindDecorations(FGameplayTag RequiredTag) const;
    FDungeonAssetList FindEntities(bool bRescan = false) const;
    UDungeonDefinition* FindDungeonDefinition(FText& Error) const;

    // Editor Python authors manual-room assets through the same rectangle brush as the viewport.
    UFUNCTION(meta = (PythonCallable))
    FText PaintRoomRectangle(UDungeonEntity* Room, FIntPoint MinCell, FIntPoint MaxCellExclusive,
        double Height, FName Group, bool bErase);

    // Asset dialogs may target the directory that was selected when they opened.
    FDungeonAssetList FindInDirectory(const FString& Directory, const UClass& AssetClass, bool bRescan = false) const;
    static FString NormalizeDirectory(const FString& Directory);
    static bool IsLibraryElement(const FAssetData& Asset);
    static bool IsInDirectory(const FAssetData& Asset, const FString& Directory);

    DECLARE_MULTICAST_DELEGATE_OneParam(FAssetsChanged, const FDungeonAssetChange&);
    FAssetsChanged::RegistrationType& OnElementsChanged() { return ElementsChanged; }
    FAssetsChanged::RegistrationType& OnEntitiesChanged() { return EntitiesChanged; }
    FAssetsChanged::RegistrationType& OnDefinitionsChanged() { return DefinitionsChanged; }
    FSimpleMulticastDelegate::RegistrationType& OnScanCompleted() { return ScanCompleted; }

private:
    FAssetsChanged ElementsChanged;
    FAssetsChanged EntitiesChanged;
    FAssetsChanged DefinitionsChanged;
    
    FSimpleMulticastDelegate ScanCompleted;

    void AssetChanged(const FAssetData& Asset);
    void AssetRemoved(const FAssetData& Asset);
    void AssetRenamed(const FAssetData& Asset, const FString& OldPath);
    void FilesLoaded();
    void MeshChanged(UObject* Object);
    void MeshPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
    void BlueprintPreCompile(UBlueprint* Blueprint);
    void BlueprintCompiled();
    void RefreshGeometryReferencers(FName SourcePackage, bool bImport);
    TSet<FName> CompilingBlueprints;
    bool bRefreshingGeometry{false};
    void NotifyLibraries(const FAssetData& Asset, const FString& OldPath, bool bRemoved);
};
