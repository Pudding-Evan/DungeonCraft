#include "Presenters/Dungeons/DungeonPresenter.h"

#include "Algo/AllOf.h"
#include "Services/DungeonAssetMetadata.h"
#include "Editor.h"
#include "Misc/TransactionObjectEvent.h"
#include "Element/DungeonElement.h"
#include "Engine/World.h"
#include "Services/Entities/EntityAssetEditor.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Generation/DungeonWorldSubsystem.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopedSlowTask.h"
#include "Services/DungeonCraftAssetSubsystem.h"
#include "Services/DungeonDefinitionEditor.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "Shared/Preview/DungeonPreviewScene.h"
#include "UObject/UnrealType.h"

static FString DungeonPresenterDescribeInstance(const FDungeonLayoutInstance& Instance)
{
    if (Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityRoom)
    {
        return FString::Printf(TEXT("%s room  |  Depth %d"), Instance.bManualRoom ? TEXT("Manual") : TEXT("Procedural"), Instance.Depth);
    }
    const TCHAR* Label = Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityDoor ? TEXT("Door") : TEXT("Corridor");
    return FString::Printf(TEXT("%s  |  W%d (%d cells wide)"), Label, Instance.Data.Openings[0].WidthInCells, Instance.Data.Openings[0].WidthInCells);
}

FDungeonPresenter::FDungeonPresenter(const TSharedRef<FDungeonPreviewScene>& Scene)
    : PreviewScene(Scene)
{
}

void FDungeonPresenter::Initialize()
{
    UDungeonCraftAssetSubsystem& Assets = UDungeonCraftAssetSubsystem::Get();
    Assets.OnEntitiesChanged().AddSP(this, &FDungeonPresenter::OnAssetChanged);
    Assets.OnDefinitionsChanged().AddSP(this, &FDungeonPresenter::OnAssetChanged);
    Assets.OnScanCompleted().AddSP(this, &FDungeonPresenter::OnFilesLoaded);
    FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FDungeonPresenter::OnPropertyChanged);
    FCoreUObjectDelegates::OnObjectModified.AddSP(this, &FDungeonPresenter::OnObjectModified);
    FCoreUObjectDelegates::OnObjectTransacted.AddSP(this, &FDungeonPresenter::OnObjectTransacted);
    if (GEditor) { GEditor->RegisterForUndo(this); }
    RefreshLibrary();
}

FDungeonPresenter::~FDungeonPresenter()
{
    FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
    FCoreUObjectDelegates::OnObjectModified.RemoveAll(this);
    FCoreUObjectDelegates::OnObjectTransacted.RemoveAll(this);
    if (GEditor) { GEditor->UnregisterForUndo(this); }
}

void FDungeonPresenter::RefreshLibrary()
{
    bReloadAssets = false;
    SelectDungeon(UDungeonCraftAssetSubsystem::Get().FindDungeonDefinition(QueryError));
    FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindEntities();
    FolderError = Query.Error;
    if (HasDungeon())
    {
        // Keep selected entries removable after an entity moves outside the library or is deleted.
        for (UDungeonEntity* Entity : EditedDungeon->Catalog) { Query.Assets.AddUnique(FAssetData(Entity)); }
    }
    Library = FEntityAssetEditor::ReadItems(Query.Assets);
    OnLibraryChanged.ExecuteIfBound();
}

bool FDungeonPresenter::IsIncluded(const FDungeonEntityAssetItem& Item) const
{
    if (!HasDungeon()) { return false; }
    if (!Item.Asset.IsValid()) { return EditedDungeon->Catalog.Contains(nullptr); }
    // Every included entity is kept loaded by the definition.
    const auto* Entity = Cast<UDungeonEntity>(Item.Asset.FastGetAsset());
    return Entity && EditedDungeon->Catalog.Contains(Entity);
}

UDungeonEntity* FDungeonPresenter::LoadCandidate(const FDungeonEntityAssetItem& Item) const
{
    return Cast<UDungeonEntity>(Item.Asset.GetAsset());
}

void FDungeonPresenter::SetIncluded(const FDungeonEntityAssetItem& Item, bool bInclude)
{
    if (HasDungeon()) { FDungeonDefinitionEditor::SetCandidate(*EditedDungeon.Get(), LoadCandidate(Item), bInclude); }
}

UDungeonEntity* FDungeonPresenter::GetSelectedSource() const
{
    UDungeonEntity* Source = Layout && Layout->Instances.IsValidIndex(Selected) ? Layout->Instances[Selected].Entity.Get() : nullptr;
    return IsValid(Source) ? Source : nullptr;
}

void FDungeonPresenter::SelectDungeon(UDungeonDefinition* Dungeon)
{
    if (EditedDungeon.Get() == Dungeon) { return; }
    bGeneratePending = false;
    bInvalidateLayout = false;
    bClearDefinition = false;
    EditedDungeon.Reset(Dungeon);
    OnDefinitionChanged.ExecuteIfBound();
    ClearLayout(Dungeon ? FText::GetEmpty() : FText::FromString(TEXT("Dungeon unavailable.")));
}

void FDungeonPresenter::ClearLayout(const FText& Message)
{
    bRefreshFog = false;
    FogError = FText::GetEmpty();
    Selected = INDEX_NONE;
    LayoutSummary = FText::GetEmpty();
    Layout.Reset();
    if (UWorld* World = PreviewScene->GetWorld()) { World->GetSubsystem<UDungeonWorldSubsystem>()->ClearDungeon(); }
    SpawnError = FText::GetEmpty();
    Instances.Reset();
    OnLayoutChanged.ExecuteIfBound({});
    Status = Message;
}

void FDungeonPresenter::SelectInstance(int32 Index)
{
    Selected = Layout && Layout->Instances.IsValidIndex(Index) ? Index : INDEX_NONE;
    OnSelectionChanged.ExecuteIfBound();
}

void FDungeonPresenter::SetSeed(int32 Seed)
{
    if (HasDungeon()) { FDungeonDefinitionEditor::SetPreviewSeed(*EditedDungeon.Get(), Seed); }
}

void FDungeonPresenter::RequestGenerate()
{
    if (!CanGenerate()) { return; }
    bGeneratePending = true;
    Status = FText::FromString(TEXT("Generating dungeon..."));
}

void FDungeonPresenter::Generate()
{
    bGeneratePending = false;
    if (!HasDungeon()) { return; }
    TGuardValue<bool> Guard(bGenerating, true);
    const TStrongObjectPtr<UDungeonDefinition> Source(EditedDungeon.Get());
    ClearLayout(FText::FromString(TEXT("Generating dungeon...")));
    FScopedSlowTask Progress(2, FText::FromString(TEXT("Generating dungeon")));
    Progress.MakeDialog(false);
    Progress.EnterProgressFrame(1, FText::FromString(TEXT("Placing rooms and connecting openings...")));
    const double Start = FPlatformTime::Seconds();
    FText Error;
    UWorld* World = PreviewScene->GetWorld();
    if (!World) { return; }
    UDungeonWorldSubsystem& WorldDungeon = *World->GetSubsystem<UDungeonWorldSubsystem>();
    const bool bGenerated = WorldDungeon.GenerateDungeon(*Source.Get(), Source->PreviewSeed, Error);
    const double GenerationSeconds = FPlatformTime::Seconds() - Start;
    if (EditedDungeon.Get() != Source.Get() || bInvalidateLayout || bClearDefinition)
    {
        ClearLayout(FText::FromString(TEXT("Preview out of date.")));
        return;
    }
    if (!bGenerated)
    {
        Status = FText::Format(FText::FromString(TEXT("Generation failed: {0}")), Error);
        return;
    }
    Progress.EnterProgressFrame(1, FText::FromString(TEXT("Preparing preview...")));
    if (PreviewScene->GetWorld() != World) { return; }
    Layout = WorldDungeon.GetLayout();
    const FDungeonLayoutCounts Counts = Layout->GetCounts();
    LayoutSummary = FText::FromString(FString::Printf(TEXT("Generated seed %d   |   %d rooms (%d manual / %d procedural)   |   %d corridors   |   %d doors   |   %d wing pairs   |   %d loops   |   %.2fs"),
        Layout->Seed, Counts.Rooms, Counts.ManualRooms, Counts.Rooms - Counts.ManualRooms,
        Counts.Corridors, Counts.Doors, Layout->WingPairs, Counts.Loops, GenerationSeconds));
    WorldDungeon.SpawnDungeonActors(SpawnError);
    for (int32 Index = 0; Index < Layout->Instances.Num(); ++Index)
    {
        const FDungeonLayoutInstance& Instance = Layout->Instances[Index];
        auto Item = MakeShared<FDungeonInstanceListItem>();
        Item->Instance = Index;
        Item->Name = FText::Format(FText::FromString(TEXT("{0}. {1}")), FText::AsNumber(Index + 1),
            IsValid(Instance.Entity.Get()) ? Instance.Entity->DisplayName : FText::FromString(TEXT("Missing source")));
        Item->Description = FText::FromString(DungeonPresenterDescribeInstance(Instance));
        Instances.Add(Item);
    }
    OnLayoutChanged.ExecuteIfBound(WorldDungeon.GetDungeonActors());
    Status = FText::GetEmpty();
}

FText FDungeonPresenter::GetSummary() const
{
    return bGenerating || bGeneratePending ? FText::GetEmpty() : LayoutSummary;
}

FText FDungeonPresenter::GetSelectionText() const
{
    if (!Layout || !Layout->Instances.IsValidIndex(Selected)) { return FText::GetEmpty(); }
    const FDungeonLayoutInstance& Instance = Layout->Instances[Selected];
    const FString Name = IsValid(Instance.Entity.Get()) ? Instance.Entity->DisplayName.ToString() : TEXT("Missing source");
    const int32 Connections = Instance.GetConnections().Num();
    return FText::FromString(FString::Printf(TEXT("%s\n%s  |  Instance %d\nOrigin (%d, %d)  |  Rotation %d degrees\n%d walk cells  |  %d connections  |  %d sealed openings\nInstance seed %d"),
        *Name, *DungeonPresenterDescribeInstance(Instance), Selected + 1, Instance.GridTransform.Origin.X, Instance.GridTransform.Origin.Y,
        Instance.GridTransform.QuarterTurns * 90, Instance.Data.Grid.WalkCells.Positions.Num(), Connections,
        Instance.Data.Openings.Num() - Connections, Instance.Seed));
}

FText FDungeonPresenter::GetStatus(const FText& ViewportError) const
{
    TArray<FString> Messages;
    const auto AddMessage = [&Messages](const FText& Message)
    {
        if (!Message.IsEmpty()) { Messages.Add(Message.ToString()); }
    };
    AddMessage(QueryError);
    AddMessage(Status);
    AddMessage(FogError);
    if (Layout)
    {
        for (const FText& Warning : Layout->Warnings) { AddMessage(Warning); }
        AddMessage(SpawnError);
        AddMessage(ViewportError);
    }
    return FText::FromString(FString::Join(Messages, TEXT("\n")));
}

void FDungeonPresenter::SaveDungeon()
{
    if (HasDungeon())
    {
        FText Error;
        Status = FDungeonDefinitionEditor::SaveDungeon(*EditedDungeon.Get(), Error) ? FText::FromString(TEXT("Dungeon configuration saved.")) : Error;
    }
}

void FDungeonPresenter::Tick()
{
    if (bGenerating || !PreviewScene->GetWorld()) { return; }
    if (bClearDefinition) { bClearDefinition = false; SelectDungeon(nullptr); }
    if (bReloadAssets) { RefreshLibrary(); }
    if (bInvalidateLayout)
    {
        bInvalidateLayout = false;
        ClearLayout(FText::FromString(TEXT("Preview out of date.")));
    }
    if (bRefreshFog)
    {
        bRefreshFog = false;
        FogError = FText::GetEmpty();
        if (HasDungeon())
        {
            PreviewScene->GetWorld()->GetSubsystem<UDungeonWorldSubsystem>()->UpdateCavernFog(EditedDungeon->CavernSettings, FogError);
        }
    }
    if (bGeneratePending) { Generate(); }
}

bool FDungeonPresenter::UsesObject(const UObject* Object) const
{
    if (!Object || !HasDungeon()) { return false; }
    if (Object == EditedDungeon.Get()) { return true; }
    if (const UDungeonEntity* Entity = Cast<UDungeonEntity>(Object))
    {
        if (EditedDungeon->Catalog.Contains(Entity)) { return true; }
    }
    if (Layout && Object->IsA<UDungeonElement>())
    {
        for (const FDungeonLayoutInstance& Instance : Layout->Instances)
        {
            const auto Uses = [Object](const FDungeonElementPlacement& Placement) { return Placement.Element.Get() == Object; };
            if (Instance.Data.Placements.ContainsByPredicate(Uses) || Instance.Data.Decorations.ContainsByPredicate(Uses)) { return true; }
        }
    }
    return false;
}

void FDungeonPresenter::OnObjectModified(UObject* Object)
{
    // The definition's property event distinguishes layout edits from a seed for the next run.
    if (Object != EditedDungeon.Get() && UsesObject(Object)) { bInvalidateLayout = true; }
}

bool FDungeonPresenter::IsFogProperty(FName Property) const
{
    if (Property == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, CavernSettings))
    {
        const UWorld* World = PreviewScene->GetWorld();
        return !Layout || (World && World->GetSubsystem<UDungeonWorldSubsystem>()->MatchesCavernWall(EditedDungeon->CavernSettings));
    }
    return Property == GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FloorFogDensity)
        || Property == GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogDensityDoublingDepth)
        || Property == GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogColor)
        || Property == GET_MEMBER_NAME_CHECKED(FDungeonCavernSettings, FogFill);
}

bool FDungeonPresenter::IsFogTransaction(UObject* Object, const FTransactionObjectEvent& Event) const
{
    const TArray<FName>& Fields = Event.GetChangedProperties();
    return HasDungeon() && Object == EditedDungeon.Get() && !Event.HasNonPropertyChanges() && !Fields.IsEmpty()
        && Algo::AllOf(Fields, [this](FName Field) { return IsFogProperty(Field); });
}

void FDungeonPresenter::OnObjectTransacted(UObject* Object, const FTransactionObjectEvent& Event)
{
    if (Event.GetEventType() == ETransactionObjectEventType::UndoRedo && IsFogTransaction(Object, Event))
    {
        bRefreshFog = true;
    }
}

void FDungeonPresenter::OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
    if (HasDungeon() && Object == EditedDungeon.Get()
        && (IsFogProperty(Event.GetPropertyName()) || IsFogProperty(Event.GetMemberPropertyName())))
    {
        bRefreshFog = true;
        return;
    }
    if (Object == EditedDungeon.Get() && (Event.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, PreviewSeed)
        || (GIsTransacting && !Event.Property)))
    {
        // Undo reports its changed fields in MatchesContext after the unnamed property event.
        return;
    }
    if (Object == GetDefault<UDungeonCraftEditorSettings>()) { bReloadAssets = true; }
    if (UsesObject(Object)) { bInvalidateLayout = true; }
    if (Object && Object->IsA<UDungeonEntity>()) { bReloadAssets = true; }
}
void FDungeonPresenter::OnAssetChanged(const FDungeonAssetChange& Change)
{
    UObject* Object = Change.Asset.FastGetAsset();
    // The live definition's property events already apply edits. A save only updates its asset metadata.
    if (Object != EditedDungeon.Get() || Change.bRemoved) { bInvalidateLayout |= UsesObject(Object); }
    if (Change.bRemoved && HasDungeon() && Change.Asset.GetSoftObjectPath() == FSoftObjectPath(EditedDungeon.Get()))
    {
        bClearDefinition = true;
    }
    bReloadAssets = true;
}
void FDungeonPresenter::OnFilesLoaded() { bReloadAssets = true; }
bool FDungeonPresenter::MatchesContext(const FTransactionContext& Context, const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const
{
    return Objects.ContainsByPredicate([this](const auto& Entry)
    {
        const FTransactionObjectEvent& Event = Entry.Value;
        const TArray<FName>& Fields = Event.GetChangedProperties();
        if (IsFogTransaction(Entry.Key, Event)) { return false; }
        if (Entry.Key == EditedDungeon.Get() && !Event.HasNonPropertyChanges() && Fields.Num() == 1
            && Fields[0] == GET_MEMBER_NAME_CHECKED(UDungeonDefinition, PreviewSeed)) { return false; }
        return UsesObject(Entry.Key);
    });
}

void FDungeonPresenter::PostUndo(bool bSuccess)
{
    if (!bSuccess) { return; }
    bInvalidateLayout = true;
    bReloadAssets = true;
    if (HasDungeon()) { OnDefinitionChanged.ExecuteIfBound(); }
}
void FDungeonPresenter::PostRedo(bool bSuccess) { PostUndo(bSuccess); }
