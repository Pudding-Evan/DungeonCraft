#include "Services/Entities/EntityAssetEditor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "PCGGraph.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "Services/DungeonCraftAssetSubsystem.h"
#include "Services/DungeonAssetMetadata.h"
#include "AssetToolsModule.h"
#include "Generation/DungeonDefinition.h"
#include "DungeonCraftTags.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Models/Entities/EntityPageItems.h"
#include "Factories/DataAssetFactory.h"
#include "FileHelpers.h"
#include "IAssetTools.h"
#include "Misc/PackageName.h"
#include "ObjectTools.h"
#include "ScopedTransaction.h"
#include "UObject/AssetRegistryTagsContext.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

static FString DungeonEntityAssetName(const FString& DisplayName)
{
    return TEXT("DA_") + DisplayName.Replace(TEXT(" "), TEXT("_"));
}

TOptional<EDungeonRoomMode> FEntityAssetEditor::GetRoomMode(const FAssetData& Asset)
{
    const auto Mode = FEntityAssetMetadata::GetEnum(Asset, GET_MEMBER_NAME_CHECKED(UDungeonEntity, RoomMode), &UDungeonEntity::RoomMode);
    if (Mode.IsSet() && (Mode.GetValue() == EDungeonRoomMode::Manual || Mode.GetValue() == EDungeonRoomMode::Procedural)) { return Mode; }
    return {};
}

static TSharedRef<FDungeonEntityAssetItem> DungeonReadEntityItem(const FAssetData& Asset)
{
    auto Item = MakeShared<FDungeonEntityAssetItem>();
    Item->Asset = Asset;
    if (!Asset.IsValid()) { Item->Name = FText::FromString(TEXT("Missing entity")); return Item; }
    Item->Name = FEntityAssetMetadata::GetName(Asset);
    Item->Tags = FEntityAssetMetadata::GetTags(Asset);
    const FGameplayTag Family = FDungeonCraftTags::GetEntityFamily(Item->Tags);
    if (Family == DungeonCraftTag_EntityRoom)
    {
        Item->RoomMode = FEntityAssetEditor::GetRoomMode(Asset);
        if (Item->RoomMode.IsSet())
        {
            Item->Group = Item->RoomMode.GetValue() == EDungeonRoomMode::Manual
                ? EDungeonCandidateGroup::ManualRoom : EDungeonCandidateGroup::ProceduralRoom;
        }
    }
    else if (Family == DungeonCraftTag_EntityCorridor) { Item->Group = EDungeonCandidateGroup::Corridor; }
    else if (Family == DungeonCraftTag_EntityDoor) { Item->Group = EDungeonCandidateGroup::Door; }
    return Item;
}

TArray<TSharedPtr<FDungeonEntityAssetItem>> FEntityAssetEditor::ReadItems(TConstArrayView<FAssetData> Assets)
{
    TArray<TSharedPtr<FDungeonEntityAssetItem>> Items;
    Items.Reserve(Assets.Num());
    for (const FAssetData& Asset : Assets) { Items.Add(DungeonReadEntityItem(Asset)); }
    Items.Sort([](const auto& A, const auto& B) { return A->Name.CompareTo(B->Name) < 0; });
    return Items;
}

void FEntityAssetEditor::PreparePreview(FDungeonEntityAssetItem& Item)
{
    if (Item.bHasPreview) { return; }
    Item.bHasPreview = true;
    const auto* Entity = Cast<UDungeonEntity>(Item.Asset.GetAsset());
    if (!Entity || Item.Group == EDungeonCandidateGroup::Unavailable)
    {
        Item.Detail = FText::FromString(TEXT("Unavailable"));
        Item.bCanInclude = false;
        return;
    }
    int32 Openings = 0;
    int32 Width = 0;
    if (Entity->IsManualRoom())
    {
        if (!Entity->BuildEditedGrid(INDEX_NONE, Item.Grid, Item.Error))
        {
            Item.bCanInclude = false;
            Item.Detail = FText::FromString(TEXT("Preview unavailable"));
            return;
        }
        Openings = Entity->Openings.Num();
        if (Openings == 0)
        {
            Item.bCanInclude = false;
            Item.Error = FText::FromString(TEXT("Room has no openings."));
        }
    }
    else
    {
        // Corridors use a representative straight section, independent of the route in the entity editor.
        FDungeonEntityBuildParameters Parameters;
        Parameters.Seed = Entity->PreviewSeed;
        Parameters.bDeferDecorations = true;
        Parameters.Corridor.Segments[0].Length = 3;
        FDungeonEntityInstanceData Data;
        if (!FDungeonEntityBuilder::Build(*Entity, Parameters, Data, Item.Error))
        {
            Item.Detail = FText::FromString(TEXT("Preview unavailable"));
            return;
        }
        Item.Grid = MoveTemp(Data.Grid);
        Openings = Data.Openings.Num();
        if (Entity->GetFamilyTag() != DungeonCraftTag_EntityRoom) { Width = Data.Openings[0].WidthInCells; }
    }
    Item.Bounds = Item.Grid.GetOccupiedCells().GetBounds();
    Item.Detail = Entity->GetFamilyTag() == DungeonCraftTag_EntityRoom
        ? FText::Format(FText::FromString(TEXT("{0} x {1} cells | {2} openings")), Item.Bounds.Width(), Item.Bounds.Height(), Openings)
        : FText::Format(FText::FromString(TEXT("{0} cells wide")), Width);
}

UDungeonEntity* FEntityAssetEditor::CreateEntity(const FString& RequestedName, const FString& Directory,
    FGameplayTag TypeTag, EDungeonRoomMode RoomMode, FText& Error)
{
    const FString Name = RequestedName.TrimStartAndEnd();
    if (!ValidateName(Name, Directory, nullptr, Error)) { return nullptr; }
    const FGameplayTag Family = FDungeonCraftTags::GetEntityFamily(FGameplayTagContainer(TypeTag));
    if (!Family.IsValid())
    {
        Error = FText::FromString(TEXT("Choose a Room, Corridor or Door type tag."));
        return nullptr;
    }
    if (Family == DungeonCraftTag_EntityRoom && RoomMode != EDungeonRoomMode::Manual && RoomMode != EDungeonRoomMode::Procedural)
    {
        Error = FText::FromString(TEXT("Choose Manual or Procedural for the room."));
        return nullptr;
    }
    TStrongObjectPtr<UDataAssetFactory> Factory(NewObject<UDataAssetFactory>());
    Factory->DataAssetClass = UDungeonEntity::StaticClass();
    UDungeonEntity* Entity = Cast<UDungeonEntity>(FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get()
        .CreateAsset(DungeonEntityAssetName(Name), Directory, UDungeonEntity::StaticClass(), Factory.Get()));
    if (!Entity)
    {
        Error = FText::FromString(TEXT("Could not create the entity. Check the folder and Output Log."));
        return nullptr;
    }
    Entity->DisplayName = FText::FromString(Name);
    Entity->Tags.AddTag(TypeTag);
    Entity->OpeningRules = FDungeonOpeningRules::ForEntityFamily(Family);
    if (Family == DungeonCraftTag_EntityRoom) { Entity->RoomMode = RoomMode; }
    if (FDungeonRoomDecorations::SupportsFloor(Family))
    {
        Entity->Decorations.VegetationGraph = GetDefault<UDungeonCraftEditorSettings>()->DefaultVegetationGraph.LoadSynchronous();
    }
    Entity->MarkPackageDirty();
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .AssetUpdateTags(Entity, EAssetRegistryTagsCaller::FullUpdate);
    Error = FText::GetEmpty();
    return Entity;
}

UDungeonEntity* FEntityAssetEditor::DuplicateEntity(UDungeonEntity& Entity, FText& Error)
{
    Error = FText::GetEmpty();
    const TStrongObjectPtr<UDungeonEntity> Source(&Entity);
    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    FString PackageName, AssetName;
    AssetTools.CreateUniqueAssetName(Entity.GetOutermost()->GetName(), TEXT("_Copy"), PackageName, AssetName);
    UDungeonEntity* Copy = Cast<UDungeonEntity>(AssetTools.DuplicateAsset(
        AssetName, FPackageName::GetLongPackagePath(PackageName), &Entity));
    if (!Copy)
    {
        Error = FText::FromString(TEXT("Could not duplicate the entity."));
        return nullptr;
    }
    Copy->Modify();
    FString Name = AssetName;
    Name.RemoveFromStart(TEXT("DA_"));
    Copy->DisplayName = FText::FromString(Name);
    Copy->MarkPackageDirty();
    Copy->PostEditChange();
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .AssetUpdateTags(Copy, EAssetRegistryTagsCaller::FullUpdate);
    return Copy;
}

static void DungeonRefreshCatalogReferencesBeforeRename()
{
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
}

bool FEntityAssetEditor::RenameEntity(UDungeonEntity& Entity, const FString& RequestedName,
    const FString& Directory, FText& Error)
{
    const TStrongObjectPtr<UDungeonEntity> EntityGuard(&Entity);
    const FString Name = RequestedName.TrimStartAndEnd();
    if (!ValidateName(Name, Directory, &Entity, Error)) { return false; }
    const FString AssetName = DungeonEntityAssetName(Name);
    if (Entity.GetName() != AssetName)
    {
        DungeonRefreshCatalogReferencesBeforeRename();
        const FString PackageDirectory = FPackageName::GetLongPackagePath(Entity.GetOutermost()->GetName());
        if (!FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get()
            .RenameAssets({ FAssetRenameData(&Entity, PackageDirectory, AssetName) }))
        {
            Error = FText::FromString(TEXT("Rename did not finish."));
            return false;
        }
    }
    if (Entity.DisplayName.ToString() == Name) { return true; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Rename Entity")));
    Entity.Modify();
    Entity.DisplayName = FText::FromString(Name);
    FPropertyChangedEvent Event(FindFProperty<FProperty>(UDungeonEntity::StaticClass(),
        GET_MEMBER_NAME_CHECKED(UDungeonEntity, DisplayName)), EPropertyChangeType::ValueSet);
    Entity.PostEditChangeProperty(Event);
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .AssetUpdateTags(&Entity, EAssetRegistryTagsCaller::FullUpdate);
    return true;
}

bool FEntityAssetEditor::SaveEntityWithDialog(UDungeonEntity& Entity, FText& Error)
{
    if (Entity.PreviewSeed < 1)
    {
        Error = FText::FromString(TEXT("Preview Seed must be a positive integer."));
        return false;
    }
    const TStrongObjectPtr<UDungeonEntity> EntityGuard(&Entity);
    if (!Entity.ValidateLayout(Error)) { return false; }
    const auto Result = FEditorFileUtils::PromptForCheckoutAndSave({ Entity.GetOutermost() }, false, false);
    if (Result == FEditorFileUtils::PR_Success) { return true; }
    Error = FText::FromString(Result == FEditorFileUtils::PR_Cancelled || Result == FEditorFileUtils::PR_Declined
        ? TEXT("Save canceled. Your changes are still in the editor.")
        : TEXT("Save did not finish. Check the Output Log. Your changes are still in the editor."));
    return false;
}

bool FEntityAssetEditor::DeleteEntityWithDialog(const FAssetData& Asset, FText& Error)
{
    Error = FText::GetEmpty();
    if (!Asset.IsValid() || !Asset.IsInstanceOf(UDungeonEntity::StaticClass(), EResolveClass::Yes))
    {
        Error = FText::FromString(TEXT("Select a valid entity asset."));
        return false;
    }
    if (ObjectTools::DeleteAssets({ Asset }, true) > 0) { return true; }
    Error = FText::FromString(TEXT("Delete canceled or did not finish."));
    return false;
}

bool FEntityAssetEditor::ValidateName(const FString& Name, const FString& EntityDirectory,
    const UDungeonEntity* Ignored, FText& Error)
{
    Error = FText::GetEmpty();
    const FString AssetName = DungeonEntityAssetName(Name);
    const FString Directory = Ignored ? FPackageName::GetLongPackagePath(Ignored->GetOutermost()->GetName()) : EntityDirectory;
    const FString PackageName = Directory / AssetName;
    if (Name.IsEmpty() || Name.Contains(TEXT("/")) || Name.Contains(TEXT("\\"))
        || !FPackageName::IsValidObjectPath(PackageName + TEXT(".") + AssetName, &Error))
    {
        if (Error.IsEmpty())
        {
            Error = FText::FromString(TEXT("Enter a valid entity name."));
        }
        return false;
    }
    const FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindInDirectory(EntityDirectory, *UDungeonEntity::StaticClass());
    if (!Query.Error.IsEmpty()) { Error = Query.Error; return false; }
    for (const FAssetData& Asset : Query.Assets)
    {
        if (Ignored && Asset.GetSoftObjectPath() == FSoftObjectPath(Ignored))
        {
            continue;
        }
        if (FEntityAssetMetadata::GetName(Asset).ToString().Equals(Name, ESearchCase::IgnoreCase))
        {
            Error = FText::FromString(TEXT("This entity name is already used."));
            return false;
        }
    }
    if ((!Ignored || !Ignored->GetOutermost()->GetName().Equals(PackageName, ESearchCase::IgnoreCase))
        && (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName)))
    {
        Error = FText::FromString(TEXT("An asset with this name already exists."));
        return false;
    }
    Error = FText::GetEmpty();
    return true;
}
