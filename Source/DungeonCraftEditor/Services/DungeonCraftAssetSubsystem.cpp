#include "Services/DungeonCraftAssetSubsystem.h"

#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Containers/Ticker.h"
#include "Editor.h"
#include "Element/DungeonElement.h"
#include "Engine/Blueprint.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "FileHelpers.h"
#include "UObject/UObjectIterator.h"
#include "Entity/DungeonEntity.h"
#include "Generation/DungeonDefinition.h"
#include "IAssetTools.h"
#include "Misc/PackageName.h"
#include "Services/DungeonAssetMetadata.h"
#include "Services/Entities/RoomBrush.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "Subsystems/ImportSubsystem.h"

static bool DungeonRefreshCatalogReferences(TConstArrayView<FAssetRenameData> Renames, TArrayView<bool>)
{
    if (!Renames.ContainsByPredicate([](const FAssetRenameData& Rename)
    {
        return !Rename.bOnlyFixSoftReferences && Cast<UDungeonEntity>(Rename.Asset.Get());
    })) { return true; }

    // AssetTools uses the on-disk dependency graph. A just-saved catalog may still be waiting for the file watcher.
    IAssetRegistry& Registry = IAssetRegistry::GetChecked();
    TArray<FAssetData> Dungeons;
    Registry.GetAssetsByClass(UDungeonDefinition::StaticClass()->GetClassPathName(), Dungeons, true);
    TArray<FString> Files;
    for (const FAssetData& Dungeon : Dungeons)
    {
        FString Filename;
        if (FPackageName::DoesPackageExist(Dungeon.PackageName.ToString(), &Filename)) { Files.AddUnique(MoveTemp(Filename)); }
    }
    if (!Files.IsEmpty()) { Registry.ScanFilesSynchronous(Files, true); }
    return true;
}

FText UDungeonCraftAssetSubsystem::PaintRoomRectangle(UDungeonEntity* Room, FIntPoint MinCell, FIntPoint MaxCellExclusive,
    double Height, FName Group, bool bErase)
{
    if (!IsValid(Room)) { return FText::FromString(TEXT("Choose a manual room to paint.")); }
    TArray<int32> Added;
    FText Error;
    FRoomBrush::Apply(*Room, FIntRect(MinCell, MaxCellExclusive), Height, Group, bErase, Added, Error);
    return Error;
}

UDungeonCraftAssetSubsystem& UDungeonCraftAssetSubsystem::Get()
{
    return *GEditor->GetEditorSubsystem<UDungeonCraftAssetSubsystem>();
}

void UDungeonCraftAssetSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    Registry.OnAssetAdded().AddUObject(this, &UDungeonCraftAssetSubsystem::AssetChanged);
    Registry.OnAssetUpdated().AddUObject(this, &UDungeonCraftAssetSubsystem::AssetChanged);
    Registry.OnAssetRemoved().AddUObject(this, &UDungeonCraftAssetSubsystem::AssetRemoved);
    Registry.OnAssetRenamed().AddUObject(this, &UDungeonCraftAssetSubsystem::AssetRenamed);
    Registry.OnFilesLoaded().AddUObject(this, &UDungeonCraftAssetSubsystem::FilesLoaded);
    IAssetTools::Get().RegisterOnAssetPreRenameDelegate(GetFName(), FAssetPreRenameEvent::CreateStatic(&DungeonRefreshCatalogReferences));
    UImportSubsystem* Imports = Collection.InitializeDependency<UImportSubsystem>();
    Imports->OnAssetReimport.AddUObject(this, &UDungeonCraftAssetSubsystem::MeshChanged);
    Imports->OnAssetPostImport.AddWeakLambda(this, [this](UFactory*, UObject* Object) { MeshChanged(Object); });
    FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &UDungeonCraftAssetSubsystem::MeshPropertyChanged);
    GEditor->OnBlueprintPreCompile().AddUObject(this, &UDungeonCraftAssetSubsystem::BlueprintPreCompile);
    GEditor->OnBlueprintCompiled().AddUObject(this, &UDungeonCraftAssetSubsystem::BlueprintCompiled);
}

void UDungeonCraftAssetSubsystem::Deinitialize()
{
    if (FAssetToolsModule* Tools = FModuleManager::GetModulePtr<FAssetToolsModule>("AssetTools"))
    {
        Tools->Get().UnregisterOnAssetPreRenameDelegate(GetFName());
    }
    GEditor->OnBlueprintPreCompile().RemoveAll(this);
    GEditor->OnBlueprintCompiled().RemoveAll(this);
    FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
    if (auto* Imports = GEditor->GetEditorSubsystem<UImportSubsystem>())
    {
        Imports->OnAssetReimport.RemoveAll(this);
        Imports->OnAssetPostImport.RemoveAll(this);
    }
    const FAssetRegistryModule* Module = FModuleManager::GetModulePtr<FAssetRegistryModule>("AssetRegistry");
    if (IAssetRegistry* Registry = Module ? Module->TryGet() : nullptr)
    {
        Registry->OnAssetAdded().RemoveAll(this);
        Registry->OnAssetUpdated().RemoveAll(this);
        Registry->OnAssetRemoved().RemoveAll(this);
        Registry->OnAssetRenamed().RemoveAll(this);
        Registry->OnFilesLoaded().RemoveAll(this);
    }
    Super::Deinitialize();
}

void UDungeonCraftAssetSubsystem::MeshChanged(UObject* Object)
{
    if (Object && (Object->IsA<UStaticMesh>() || Object->IsA<USkeletalMesh>()))
    {
        RefreshGeometryReferencers(Object->GetOutermost()->GetFName(), true);
    }
}

void UDungeonCraftAssetSubsystem::MeshPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
    if (!Object || (!Object->IsA<UStaticMesh>() && !Object->IsA<USkeletalMesh>())) { return; }
    for (TObjectIterator<UDungeonElement> It; It; ++It)
    {
        UDungeonElement* Element = *It;
        if (!Element->IsAsset()) { continue; }
        const auto* Static = Cast<UDungeonStaticMeshElement>(Element);
        const auto* Skeletal = Cast<UDungeonSkeletalMeshElement>(Element);
        if ((Static && Static->Mesh.Get() == Object) || (Skeletal && Skeletal->SkeletalMesh.Get() == Object))
        {
            if (Element->RefreshLocalBounds()) { Element->MarkPackageDirty(); }
            ElementsChanged.Broadcast({FAssetData(Element), FString(), false, false});
        }
    }
}

void UDungeonCraftAssetSubsystem::BlueprintPreCompile(UBlueprint* Blueprint)
{
    if (Blueprint && Blueprint->IsAsset() && !Blueprint->bIsRegeneratingOnLoad)
    {
        CompilingBlueprints.Add(Blueprint->GetOutermost()->GetFName());
    }
}

void UDungeonCraftAssetSubsystem::BlueprintCompiled()
{
    if (CompilingBlueprints.IsEmpty()) { return; }
    // Compilation can finish inside a package load. Spawn measurement actors after its components are ready.
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
        [this, Compiled = MoveTemp(CompilingBlueprints)](float)
        {
            for (FName Source : Compiled) { RefreshGeometryReferencers(Source, false); }
            return false;
        }));
}

void UDungeonCraftAssetSubsystem::RefreshGeometryReferencers(FName SourcePackage, bool bImport)
{
    if (bRefreshingGeometry) { return; }
    TGuardValue<bool> Guard(bRefreshingGeometry, true);
    IAssetRegistry& Registry = IAssetRegistry::GetChecked();
    TSet<FName> Visited{SourcePackage};
    TArray<FName> Sources{SourcePackage};
    TArray<UPackage*> ToSave;
    for (int32 Index = 0; Index < Sources.Num(); ++Index)
    {
        TArray<FName> Refs;
        Registry.GetReferencers(Sources[Index], Refs);
        for (FName Package : Refs)
        {
            if (Visited.Contains(Package)) { continue; }
            Visited.Add(Package);
            TArray<FAssetData> Assets;
            Registry.GetAssetsByPackageName(Package, Assets);
            for (const FAssetData& Asset : Assets)
            {
                // An actor element can reference a child Blueprint whose mesh lives on a parent.
                if (Asset.IsInstanceOf(UBlueprint::StaticClass())) { Sources.Add(Package); }
                else if (Asset.IsInstanceOf(UDungeonElement::StaticClass()))
                {
                    auto* Element = Cast<UDungeonElement>(Asset.GetAsset());
                    if (!Element) { continue; }
                    if (auto* Actor = Cast<UDungeonActorElement>(Element)) { Actor->InvalidateGridBoxes(); }
                    if (Element->RefreshLocalBounds()) { Element->MarkPackageDirty(); }
                    ElementsChanged.Broadcast({Asset, FString(), false, false});
                    if (bImport && IsRunningCommandlet() && Element->GetOutermost()->IsDirty()) { ToSave.AddUnique(Element->GetOutermost()); }
                }
            }
        }
    }
    if (!ToSave.IsEmpty() && !UEditorLoadingAndSavingUtils::SavePackages(ToSave, true))
    {
        UE_LOG(LogTemp, Error, TEXT("Could not save element bounds after importing %s."), *SourcePackage.ToString());
    }
}

FString UDungeonCraftAssetSubsystem::NormalizeDirectory(const FString& InDirectory)
{
    FString Path = InDirectory.TrimStartAndEnd();
    Path.RemoveFromEnd(TEXT("/"));
    return Path;
}

FDungeonAssetList UDungeonCraftAssetSubsystem::FindInDirectory(const FString& InDirectory, const UClass& AssetClass, bool bRescan) const
{
    FDungeonAssetList Result;
    Result.Directory = NormalizeDirectory(InDirectory);
    // A mount root is a valid folder, so validate a package path inside it.
    if (!FPackageName::IsValidLongPackageName(Result.Directory / TEXT("Asset"), false, &Result.Error)) { return Result; }

    IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    if (bRescan || Registry.IsLoadingAssets()) { Registry.ScanPathsSynchronous({Result.Directory}, bRescan); }
    FARFilter Filter;
    Filter.PackagePaths.Add(FName(*Result.Directory));
    Filter.ClassPaths.Add(AssetClass.GetClassPathName());
    Filter.bRecursivePaths = true;
    Filter.bRecursiveClasses = true;
    Registry.GetAssets(Filter, Result.Assets);
    return Result;
}

bool UDungeonCraftAssetSubsystem::IsInDirectory(const FAssetData& Asset, const FString& Directory)
{
    const FString Path = Asset.PackagePath.ToString();
    return !Directory.IsEmpty() && (Path == Directory || Path.StartsWith(Directory + TEXT("/")));
}

bool UDungeonCraftAssetSubsystem::IsLibraryElement(const FAssetData& Asset)
{
    const FString Directory = NormalizeDirectory(GetDefault<UDungeonCraftEditorSettings>()->ElementDirectory.Path);
    return IsInDirectory(Asset, Directory) && Asset.IsInstanceOf(UDungeonElement::StaticClass(), EResolveClass::Yes);
}

static FDungeonElementLibrary DungeonMakeElementLibrary(FDungeonAssetList Query, FGameplayTag RequiredTag = {})
{
    FDungeonElementLibrary Library{MoveTemp(Query.Directory), MoveTemp(Query.Error), {}};
    Library.Items.Reserve(Query.Assets.Num());
    for (const FAssetData& Asset : Query.Assets)
    {
        FGameplayTagContainer Tags = FElementAssetMetadata::GetTags(Asset).Filter(FGameplayTagContainer(DungeonCraftTag_Element));
        if (RequiredTag.IsValid() && !Tags.HasTag(RequiredTag)) { continue; }
        auto Item = MakeShared<FDungeonElementListItem>();
        Item->Asset = Asset;
        Item->Name = FElementAssetMetadata::GetName(Asset);
        Item->Tags = MoveTemp(Tags);
        if (Item->Tags.HasTag(DungeonCraftTag_ElementWall))
        {
            Item->WallShape = FElementAssetMetadata::GetEnum(Asset, GET_MEMBER_NAME_CHECKED(UDungeonElement, WallShape), &UDungeonElement::WallShape).Get(EDungeonWallShape::Unspecified);
        }
        Library.Items.Add(Item);
    }
    Library.Items.Sort([](const auto& A, const auto& B) { return A->Name.CompareTo(B->Name) < 0; });
    return Library;
}

FDungeonElementLibrary UDungeonCraftAssetSubsystem::FindElements(bool bRescan) const
{
    return DungeonMakeElementLibrary(FindInDirectory(GetDefault<UDungeonCraftEditorSettings>()->ElementDirectory.Path, *UDungeonElement::StaticClass(), bRescan));
}

FDungeonElementLibrary UDungeonCraftAssetSubsystem::FindDecorations(FGameplayTag RequiredTag) const
{
    FDungeonAssetList Query;
    IAssetRegistry::GetChecked().GetAssetsByClass(UDungeonElement::StaticClass()->GetClassPathName(), Query.Assets, true);
    return DungeonMakeElementLibrary(MoveTemp(Query), RequiredTag);
}

FDungeonAssetList UDungeonCraftAssetSubsystem::FindEntities(bool bRescan) const
{
    return FindInDirectory(GetDefault<UDungeonCraftEditorSettings>()->EntityDirectory.Path, *UDungeonEntity::StaticClass(), bRescan);
}

UDungeonDefinition* UDungeonCraftAssetSubsystem::FindDungeonDefinition(FText& Error) const
{
    const FDungeonAssetList Query = FindInDirectory(GetDefault<UDungeonCraftEditorSettings>()->DungeonDirectory.Path, *UDungeonDefinition::StaticClass());
    Error = Query.Error;
    if (!Error.IsEmpty()) { return nullptr; }
    if (Query.Assets.Num() != 1)
    {
        Error = FText::Format(FText::FromString(TEXT("Expected one dungeon in {0}; found {1}. Check the Dungeon Folder in project settings.")),
            FText::FromString(Query.Directory), FText::AsNumber(Query.Assets.Num()));
        return nullptr;
    }
    auto* Dungeon = Cast<UDungeonDefinition>(Query.Assets[0].GetAsset());
    if (!Dungeon) { Error = FText::FromString(TEXT("Could not load the project dungeon.")); }
    return Dungeon;
}

void UDungeonCraftAssetSubsystem::AssetChanged(const FAssetData& Asset) { NotifyLibraries(Asset, FString(), false); }
void UDungeonCraftAssetSubsystem::AssetRemoved(const FAssetData& Asset) { NotifyLibraries(Asset, FString(), true); }
void UDungeonCraftAssetSubsystem::AssetRenamed(const FAssetData& Asset, const FString& OldPath) { NotifyLibraries(Asset, OldPath, false); }
void UDungeonCraftAssetSubsystem::FilesLoaded() { ScanCompleted.Broadcast(); }

void UDungeonCraftAssetSubsystem::NotifyLibraries(const FAssetData& Asset, const FString& OldPath, bool bRemoved)
{
    if (!ElementsChanged.IsBound() && !EntitiesChanged.IsBound() && !DefinitionsChanged.IsBound()) { return; }

    const UClass* AssetClass = Asset.GetClass();
    TArray<FTopLevelAssetPath> Ancestors;
    if (!AssetClass)
    {
        // Registry queries also include assets whose derived class has not been loaded.
        IAssetRegistry::GetChecked().GetAncestorClassNames(Asset.AssetClassPath, Ancestors);
    }
    const auto HasClass = [&](const UClass* Base)
    {
        return AssetClass ? AssetClass->IsChildOf(Base) : Ancestors.Contains(Base->GetClassPathName());
    };
    const UDungeonCraftEditorSettings* Settings = GetDefault<UDungeonCraftEditorSettings>();
    const auto AffectsDirectory = [&](const FDirectoryPath& Folder)
    {
        const FString Directory = NormalizeDirectory(Folder.Path);
        return IsInDirectory(Asset, Directory)
            || (!Directory.IsEmpty() && OldPath.StartsWith(Directory + TEXT("/")));
    };

    if (ElementsChanged.IsBound() && HasClass(UDungeonElement::StaticClass()))
    {
        ElementsChanged.Broadcast({Asset, OldPath, AffectsDirectory(Settings->ElementDirectory), bRemoved});
    }
    else if (EntitiesChanged.IsBound() && HasClass(UDungeonEntity::StaticClass()))
    {
        // Open entities and dungeon candidates can also refer to assets outside the library.
        EntitiesChanged.Broadcast({Asset, OldPath, AffectsDirectory(Settings->EntityDirectory), bRemoved});
    }
    else if (DefinitionsChanged.IsBound() && HasClass(UDungeonDefinition::StaticClass()))
    {
        DefinitionsChanged.Broadcast({Asset, OldPath, AffectsDirectory(Settings->DungeonDirectory), bRemoved});
    }
}
