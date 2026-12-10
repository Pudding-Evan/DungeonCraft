#include "Presenters/Elements/ElementCreatePresenter.h"

#include "DungeonCraftTags.h"
#include "Services/ElementAssetEditor.h"
#include "UObject/Package.h"

FElementCreatePresenter::FElementCreatePresenter(const FString& InDirectory, const FGameplayTagContainer& InitialTags)
    : Directory(InDirectory)
{
    Draft.Reset(NewObject<UDungeonStaticMeshElement>(GetTransientPackage(), NAME_None, RF_Transient | RF_Transactional));
    Draft->Tags = InitialTags;
    Draft->Tags.RemoveTag(DungeonCraftTag_Element);
    if (!Draft->GetTypeTag().IsValid())
    {
        Draft->Tags.Reset();
    }
}

void FElementCreatePresenter::SetName(const FText& Name)
{
    Draft->DisplayName = Name;
    Error = FText::GetEmpty();
}

void FElementCreatePresenter::SetType(TSubclassOf<UDungeonElement> Type)
{
    if (Draft->GetClass() == Type.Get()) { return; }
    UDungeonElement* Next = NewObject<UDungeonElement>(GetTransientPackage(), Type.Get(), NAME_None, RF_Transient | RF_Transactional);
    Next->DisplayName = Draft->DisplayName;
    Next->Tags = Draft->Tags;
    Next->WallShape = Draft->WallShape;
    Next->WallPlacement = Draft->WallPlacement;
    Next->bBlocksSight = Draft->bBlocksSight;
    Draft.Reset(Next);
    Error = FText::GetEmpty();
}

FString FElementCreatePresenter::GetAssetPath() const
{
    return Directory / FElementAssetEditor::MakeAssetName(Draft->DisplayName.ToString());
}

bool FElementCreatePresenter::CanSubmit() const
{
    return !bSubmitting && !bCreated && !Draft->DisplayName.IsEmptyOrWhitespace();
}

bool FElementCreatePresenter::Submit()
{
    if (!CanSubmit()) { return false; }
    TGuardValue<bool> Guard(bSubmitting, true);
    const FDungeonElementCreateResult Result = FElementAssetEditor::CreateAndSaveWithDialog(Draft.Get(), Directory);
    if (!Result.Element.IsValid())
    {
        Error = Result.Error;
        return false;
    }
    // The author can retry saving an asset that already exists.
    bCreated = true;
    const FText Status = Result.bSaved ? FText::FromString(TEXT("Element created and saved."))
        : FText::Format(FText::FromString(TEXT("Element created but not saved. {0}")), Result.Error);
    OnCreated.ExecuteIfBound(FSoftObjectPath(Result.Element.Get()), Status);
    return true;
}
