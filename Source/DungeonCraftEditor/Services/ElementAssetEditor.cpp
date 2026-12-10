#include "Services/ElementAssetEditor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Services/DungeonCraftAssetSubsystem.h"
#include "Services/DungeonAssetMetadata.h"
#include "AssetToolsModule.h"
#include "Element/DungeonElement.h"
#include "Engine/Engine.h"
#include "Factories/DataAssetFactory.h"
#include "FileHelpers.h"
#include "IAssetTools.h"
#include "Misc/PackageName.h"
#include "ObjectTools.h"
#include "ScopedTransaction.h"
#include "UObject/AssetRegistryTagsContext.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

static bool DungeonElementEditor_CheckDisplayName(const FString& Name, const TArray<FAssetData>& Assets,
    const UDungeonElement* IgnoredElement, FText& Error)
{
    Error = FText::GetEmpty();
    const FString TrimmedName = Name.TrimStartAndEnd();
    if (TrimmedName.IsEmpty() || TrimmedName.Contains(TEXT("\n")) || TrimmedName.Contains(TEXT("\r")))
    {
        Error = FText::FromString(TEXT("Enter a display name on one line."));
        return false;
    }
    for (const FAssetData& Asset : Assets)
    {
        if (IgnoredElement && Asset.GetSoftObjectPath() == FSoftObjectPath(IgnoredElement))
        {
            continue;
        }
        if (FElementAssetMetadata::GetName(Asset).ToString().Equals(TrimmedName, ESearchCase::IgnoreCase))
        {
            Error = FText::Format(FText::FromString(TEXT("Display name '{0}' is already used.")), FText::FromString(TrimmedName));
            return false;
        }
    }
    return true;
}

static bool DungeonElementEditor_CheckElement(UDungeonElement* Element, FText& Error)
{
    Error = FText::GetEmpty();
    if (!IsValid(Element))
    {
        Error = FText::FromString(TEXT("The element is missing or is no longer valid."));
        return false;
    }
    Element->RefreshLocalBounds();
    return Element->ValidateConfiguration(Error);
}

FString FElementAssetEditor::MakeAssetName(const FString& Name)
{
    return TEXT("DA_") + Name.TrimStartAndEnd();
}

FAssetData FElementAssetEditor::GetThumbnailAsset(const FAssetData& Asset)
{
    const UDungeonElement* Element = Cast<UDungeonElement>(Asset.GetAsset());
    FSoftObjectPath Resource;
    if (const auto* StaticMesh = Cast<UDungeonStaticMeshElement>(Element)) { Resource = StaticMesh->Mesh.ToSoftObjectPath(); }
    else if (const auto* SkeletalMesh = Cast<UDungeonSkeletalMeshElement>(Element)) { Resource = SkeletalMesh->SkeletalMesh.ToSoftObjectPath(); }
    else if (const auto* Actor = Cast<UDungeonActorElement>(Element))
    {
        FString Path = Actor->ActorClass.ToSoftObjectPath().ToString();
        Path.RemoveFromEnd(TEXT("_C"));
        Resource = FSoftObjectPath(Path);
    }
    if (Resource.IsNull()) { return {}; }
    return FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetByObjectPath(Resource);
}

bool FElementAssetEditor::SetDisplayName(UDungeonElement* Element, const FText& Name,
    const FString& Directory, FText& Error)
{
    Error = FText::GetEmpty();
    if (!IsValid(Element) || !Element->IsAsset())
    {
        Error = FText::FromString(TEXT("Select a valid element asset."));
        return false;
    }
    TStrongObjectPtr<UDungeonElement> ElementGuard(Element);
    const FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindInDirectory(Directory, *UDungeonElement::StaticClass());
    Error = Query.Error;
    if (!Error.IsEmpty())
    {
        return false;
    }
    if (!UDungeonCraftAssetSubsystem::IsInDirectory(FAssetData(Element), Query.Directory))
    {
        Error = FText::FromString(TEXT("The element is outside the selected folder."));
        return false;
    }
    const FString TrimmedName = Name.ToString().TrimStartAndEnd();
    if (!DungeonElementEditor_CheckDisplayName(TrimmedName, Query.Assets, Element, Error))
    {
        return false;
    }
    if (Element->DisplayName.ToString() == TrimmedName)
    {
        return true;
    }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Change Element Display Name")));
    Element->Modify();
    Element->DisplayName = FText::FromString(TrimmedName);
    FPropertyChangedEvent Event(FindFProperty<FProperty>(UDungeonElement::StaticClass(),
        GET_MEMBER_NAME_CHECKED(UDungeonElement, DisplayName)), EPropertyChangeType::ValueSet);
    Element->PostEditChangeProperty(Event);
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .AssetUpdateTags(Element, EAssetRegistryTagsCaller::FullUpdate);
    return true;
}

FDungeonElementCreateResult FElementAssetEditor::CreateAndSaveWithDialog(UDungeonElement* Draft, const FString& Directory)
{
    FDungeonElementCreateResult Result;
    if (!DungeonElementEditor_CheckElement(Draft, Result.Error))
    {
        return Result;
    }

    TStrongObjectPtr<UDungeonElement> DraftGuard(Draft);
    const FString Name = Draft->DisplayName.ToString().TrimStartAndEnd();
    const FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindInDirectory(Directory, *UDungeonElement::StaticClass());
    Result.Error = Query.Error;
    if (!Result.Error.IsEmpty() || !DungeonElementEditor_CheckDisplayName(Name, Query.Assets, nullptr, Result.Error))
    {
        return Result;
    }
    const FString AssetName = MakeAssetName(Name);
    const FString PackageName = Query.Directory / AssetName;
    if (Name.Contains(TEXT("/")) || Name.Contains(TEXT("\\")))
    {
        Result.Error = FText::FromString(TEXT("A new asset name cannot contain a folder path."));
        return Result;
    }
    if (!FPackageName::IsValidLongPackageName(PackageName, false, &Result.Error)
        || !FPackageName::IsValidObjectPath(PackageName + TEXT(".") + AssetName, &Result.Error))
    {
        return Result;
    }
    if (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName))
    {
        Result.Error = FText::FromString(TEXT("An asset with this name already exists. Choose another name."));
        return Result;
    }

    TStrongObjectPtr<UDataAssetFactory> Factory(NewObject<UDataAssetFactory>());
    Factory->DataAssetClass = Draft->GetClass();
    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    Result.Element.Reset(Cast<UDungeonElement>(AssetTools.CreateAsset(AssetName, Query.Directory, Draft->GetClass(), Factory.Get())));
    if (!Result.Element.IsValid())
    {
        Result.Error = FText::FromString(TEXT("Could not create the asset. Check the file name, folder access, and Output Log."));
        return Result;
    }

    UEngine::FCopyPropertiesForUnrelatedObjectsParams CopyParams;
    CopyParams.bNotifyObjectReplacement = false;
    UEngine::CopyPropertiesForUnrelatedObjects(Draft, Result.Element.Get(), CopyParams);
    Result.Element->DisplayName = FText::FromString(Name);
    Result.Element->MarkPackageDirty();
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .AssetUpdateTags(Result.Element.Get(), EAssetRegistryTagsCaller::FullUpdate);
    Result.bSaved = SaveElementsWithDialog({ FAssetData(Result.Element.Get()) }, Query.Directory, Result.Error);
    return Result;
}

bool FElementAssetEditor::SaveElementsWithDialog(const TArray<FAssetData>& Assets,
    const FString& Directory, FText& Error)
{
    Error = FText::GetEmpty();
    if (Assets.IsEmpty())
    {
        Error = FText::FromString(TEXT("Select an element to save."));
        return false;
    }

    const FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindInDirectory(Directory, *UDungeonElement::StaticClass());
    if (!Query.Error.IsEmpty())
    {
        Error = Query.Error;
        return false;
    }
    TArray<TStrongObjectPtr<UDungeonElement>> ElementGuards;
    TArray<UPackage*> Packages;
    for (const FAssetData& Asset : Assets)
    {
        UDungeonElement* Element = Cast<UDungeonElement>(Asset.GetAsset());
        if (!DungeonElementEditor_CheckElement(Element, Error))
        {
            return false;
        }
        if (!Element->IsAsset())
        {
            Error = FText::FromString(TEXT("Create an asset before saving the draft."));
            return false;
        }
        if (!UDungeonCraftAssetSubsystem::IsInDirectory(FAssetData(Element), Query.Directory))
        {
            Error = FText::FromString(TEXT("An element is outside the selected folder."));
            return false;
        }
        ElementGuards.Emplace(Element);
        if (!DungeonElementEditor_CheckDisplayName(Element->DisplayName.ToString(), Query.Assets, Element, Error))
        {
            return false;
        }
        Packages.AddUnique(Element->GetOutermost());
    }

    // Check every element before saving any package. Keep them alive while dialogs are open.
    const auto SaveResult = FEditorFileUtils::PromptForCheckoutAndSave(Packages, true, false);
    if (SaveResult == FEditorFileUtils::PR_Success)
    {
        return true;
    }
    Error = FText::FromString(SaveResult == FEditorFileUtils::PR_Cancelled || SaveResult == FEditorFileUtils::PR_Declined
        ? TEXT("Save canceled. The assets are still in the editor. Select them and click Save to try again.")
        : TEXT("Save did not finish. Check the Output Log, then select the unsaved elements and click Save."));
    return false;
}

int32 FElementAssetEditor::DeleteElementsWithDialog(const TArray<FAssetData>& Assets,
    const FString& Directory, FText& Error)
{
    Error = FText::GetEmpty();
    const FString Folder = UDungeonCraftAssetSubsystem::NormalizeDirectory(Directory);
    if (!FPackageName::IsValidLongPackageName(Folder / TEXT("DA_Element"), false, &Error))
    {
        return 0;
    }
    TArray<FAssetData> AssetsToDelete;
    for (const FAssetData& Asset : Assets)
    {
        if (!Asset.IsValid() || !Asset.IsInstanceOf(UDungeonElement::StaticClass(), EResolveClass::Yes)
            || !UDungeonCraftAssetSubsystem::IsInDirectory(Asset, Folder))
        {
            Error = FText::FromString(TEXT("Only element assets in the selected folder can be deleted."));
            return 0;
        }
        AssetsToDelete.AddUnique(Asset);
    }
    return AssetsToDelete.IsEmpty() ? 0 : ObjectTools::DeleteAssets(AssetsToDelete, true);
}
