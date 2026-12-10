#include "Services/DungeonDefinitionEditor.h"

#include "Entity/DungeonEntity.h"
#include "FileHelpers.h"
#include "Generation/DungeonDefinition.h"
#include "ScopedTransaction.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

void FDungeonDefinitionEditor::SetCandidate(UDungeonDefinition& Dungeon, UDungeonEntity* Entity, bool bInclude)
{
    if ((bInclude && !IsValid(Entity)) || Dungeon.Catalog.Contains(Entity) == bInclude) { return; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Change Dungeon Candidates")));
    Dungeon.Modify();
    if (bInclude) { Dungeon.Catalog.Add(Entity); }
    else { Dungeon.Catalog.Remove(Entity); }
    FPropertyChangedEvent Event(FindFProperty<FProperty>(UDungeonDefinition::StaticClass(),
        GET_MEMBER_NAME_CHECKED(UDungeonDefinition, Catalog)), bInclude ? EPropertyChangeType::ArrayAdd : EPropertyChangeType::ArrayRemove);
    Dungeon.PostEditChangeProperty(Event);
}

void FDungeonDefinitionEditor::SetPreviewSeed(UDungeonDefinition& Dungeon, int32 Seed)
{
    Seed = FMath::Max(1, Seed);
    if (Dungeon.PreviewSeed == Seed) { return; }
    const TStrongObjectPtr<UDungeonDefinition> Guard(&Dungeon);
    const FScopedTransaction Transaction(FText::FromString(TEXT("Change Dungeon Seed")));
    Dungeon.Modify();
    Dungeon.PreviewSeed = Seed;
    FPropertyChangedEvent Event(FindFProperty<FProperty>(UDungeonDefinition::StaticClass(), GET_MEMBER_NAME_CHECKED(UDungeonDefinition, PreviewSeed)),
        EPropertyChangeType::ValueSet);
    Dungeon.PostEditChangeProperty(Event);
}

bool FDungeonDefinitionEditor::SaveDungeon(UDungeonDefinition& Dungeon, FText& Error)
{
    if (Dungeon.PreviewSeed < 1)
    {
        Error = FText::FromString(TEXT("Preview Seed must be a positive integer."));
        return false;
    }
    const TStrongObjectPtr<UDungeonDefinition> Guard(&Dungeon);
    if (!Dungeon.ValidateConfiguration(Error)) { return false; }
    const auto Result = FEditorFileUtils::PromptForCheckoutAndSave({Dungeon.GetOutermost()}, false, false);
    if (Result == FEditorFileUtils::PR_Success) { return true; }
    Error = FText::FromString(Result == FEditorFileUtils::PR_Cancelled || Result == FEditorFileUtils::PR_Declined
        ? TEXT("Save canceled. Your settings are still in the editor.")
        : TEXT("Save did not finish. Check the Output Log."));
    return false;
}
