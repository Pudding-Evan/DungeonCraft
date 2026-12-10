#include "Presenters/Entities/EntityPresenter.h"
#include "PCGGraph.h"

#include "Services/Entities/RoomBrush.h"
#include "Services/Entities/EntityEdit.h"
#include "Editor.h"
#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "Misc/TransactionObjectEvent.h"
#include "Services/DungeonAssetMetadata.h"
#include "Services/Entities/EntityAssetEditor.h"
#include "Services/Entities/EntityPartSlots.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "UObject/UnrealType.h"
#include "Services/DungeonCraftAssetSubsystem.h"

void FEntityPresenter::Edit(UDungeonEntity* Entity, int32 Part, bool bReveal)
{
    BeforeEdit.ExecuteIfBound();
    EditedEntity.Reset(Entity);
    EditedFamily = Entity ? Entity->GetFamilyTag() : FGameplayTag();
    if (Entity) { Entity->SetFlags(RF_Transactional); }
    PartIndex = Part;
    Group = NAME_None;
    Selection.Reset();
    StatusText = FText::GetEmpty();
    bRefreshPreview = false;
    bForcePreviewRebuild = false;
    UpdatePreviewElements();
    OnEntityChanged.ExecuteIfBound(false);
    if (bReveal && Entity)
    {
        if (!EntityFilter.MatchesSearch(GetName(), Entity->Tags)) { EntityFilter.SetSearch({}); }
        if (!EntityFilter.Tags.IsEmpty() && !Entity->Tags.HasAny(EntityFilter.Tags)) { EntityFilter.Tags.Reset(); }
        ReloadEntities();
    }
}

bool FEntityPresenter::CanEditPlacements() const
{
    return FEntityEdit::CanEditPlacements(EditedEntity.Get(), PartIndex);
}

void FEntityPresenter::SetSelection(const TArray<int32>& Indices)
{
    Selection = Indices;
    ReconcileSelection();
}

void FEntityPresenter::ReconcileSelection()
{
    if (!CanEditPlacements())
    {
        Selection.Reset();
        if (!Group.IsNone()) { Group = NAME_None; OnGroupChanged.ExecuteIfBound(Group); }
        return;
    }
    const auto& Placements = EditedEntity->GetPlacements(PartIndex);
    if (!Group.IsNone() && !EditedEntity->GetPlacementGroups(PartIndex).Contains(Group)
        && !Placements.ContainsByPredicate([this](const auto& Placement) { return Placement.GroupName == Group; }))
    {
        Group = NAME_None;
        OnGroupChanged.ExecuteIfBound(Group);
    }
    Selection.RemoveAll([&Placements](int32 Index) { return !Placements.IsValidIndex(Index); });
}

void FEntityPresenter::Add(const FAssetData& Asset, const FTransform& Transform)
{
    if (!CanEditPlacements() || !UDungeonCraftAssetSubsystem::IsLibraryElement(Asset)) { return; }
    BeforeEdit.ExecuteIfBound();
    UDungeonElement* Element = Cast<UDungeonElement>(Asset.GetAsset());
    if (!IsValid(Element)) { return; }
    const int32 Index = FEntityEdit::AddPlacement(*EditedEntity.Get(), PartIndex, *Element, Transform, Group, StatusText);
    if (Index != INDEX_NONE) { Selection = {Index}; StatusText = FText::GetEmpty(); }
}

void FEntityPresenter::AddOpeningAt(const FVector2D& GridPoint, int32 Width, FText& Error)
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    FEntityEdit::AddRoomOpening(*EditedEntity.Get(), GridPoint, Width, Error);
}

void FEntityPresenter::RemoveOpening(int32 Index, FText& Error)
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    FEntityEdit::RemoveRoomOpening(*EditedEntity.Get(), Index, Error);
}

void FEntityPresenter::BeginPlacementEdit()
{
    // The native Details editor has already opened its transaction.
    if (CanEditPlacements()) { EditedEntity->Modify(); }
}

void FEntityPresenter::ApplyPlacementDetails(const TArray<FDungeonElementPlacement*>& Values, EPropertyChangeType::Type ChangeType)
{
    if (CanEditPlacements()) { FEntityEdit::ApplyPlacementDetails(*EditedEntity.Get(), PartIndex, Selection, Values, ChangeType); }
}

void FEntityPresenter::Duplicate()
{
    if (!CanEditPlacements() || Selection.IsEmpty()) { return; }
    BeforeEdit.ExecuteIfBound();
    TArray<int32> Copies = FEntityEdit::DuplicatePlacements(*EditedEntity.Get(), PartIndex, Selection, StatusText);
    if (!Copies.IsEmpty()) { Selection = MoveTemp(Copies); }
}

void FEntityPresenter::Remove()
{
    if (!CanEditPlacements() || Selection.IsEmpty()) { return; }
    BeforeEdit.ExecuteIfBound();
    if (FEntityEdit::RemovePlacements(*EditedEntity.Get(), PartIndex, Selection)) { Selection.Reset(); }
}

void FEntityPresenter::Initialize()
{
    UDungeonCraftAssetSubsystem& Assets = UDungeonCraftAssetSubsystem::Get();
    Assets.OnEntitiesChanged().AddSP(this, &FEntityPresenter::OnEntitiesChanged);
    Assets.OnElementsChanged().AddSP(this, &FEntityPresenter::OnElementsChanged);
    Assets.OnScanCompleted().AddSP(this, &FEntityPresenter::OnFilesLoaded);
    FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FEntityPresenter::OnPropertyChanged);
    if (GEditor) { GEditor->RegisterForUndo(this); }
    ReloadEntities();
    ReloadPalette();
}

FEntityPresenter::~FEntityPresenter()
{
    FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
    if (GEditor) { GEditor->UnregisterForUndo(this); }
}

void FEntityPresenter::ApplyPendingUpdates()
{
    if (bDeleting) { return; }
    if (bReloadEntities) { ReloadEntities(); }
    if (bReloadPalette) { ReloadPalette(); }
    if (bRefreshPreview) { RefreshPreview(); }
}

void FEntityPresenter::UpdatePreviewElements()
{
    PreviewElements.Reset();
    const UDungeonEntity* Entity = GetEntity();
    if (!Entity) { return; }

    const auto Collect = [this](const FDungeonElementPlacement& Placement)
    {
        if (IsValid(Placement.Element.Get())) { PreviewElements.Add(FSoftObjectPath(Placement.Element.Get())); }
    };
    const auto CollectPalette = [this](const auto& Candidates)
    {
        for (const auto& Element : Candidates) { if (Element) { PreviewElements.Add(FSoftObjectPath(Element.Get())); } }
    };
    const FGameplayTag Family = Entity->GetFamilyTag();
    const auto& Settings = Entity->Decorations;
    if (Settings.bEnabled && Settings.bFloor && FDungeonRoomDecorations::SupportsFloor(Family))
    {
        CollectPalette(Settings.Grass);
        CollectPalette(Settings.Pebbles);
        CollectPalette(Settings.Flowers);
        if (Settings.VegetationGraph) { PreviewElements.Add(FSoftObjectPath(Settings.VegetationGraph.Get())); }
    }
    if (Settings.bEnabled && Settings.bWalls && FDungeonRoomDecorations::SupportsWalls(Family))
    {
        CollectPalette(Settings.Banners);
        CollectPalette(Settings.WallAccents);
        CollectPalette(Settings.WallFootMoss);
    }
    if (Family == DungeonCraftTag_EntityRoom)
    {
        const FDungeonRoomParts& Parts = Entity->RoomParts;
        for (const auto& Floor : Parts.Floors) { Collect(Floor); }
        for (const auto* Slot : {&Parts.Wall1m, &Parts.Wall2m, &Parts.Corner, &Parts.InnerCorner}) { Collect(*Slot); }
        if (Entity->IsManualRoom()) { for (const auto& Placement : Entity->Placements) { Collect(Placement); } }
    }
    else if (Family == DungeonCraftTag_EntityDoor)
    {
        Collect(Entity->DoorRules.Floor);
        Collect(Entity->DoorRules.Door);
    }
    else if (Family == DungeonCraftTag_EntityCorridor)
    {
        for (const auto& Part : Entity->Corridor.Parts)
        {
            for (const auto& Placement : Part.Placements) { Collect(Placement); }
        }
    }
}

void FEntityPresenter::RefreshPreview()
{
    if (GetEntity() && GetEntity()->GetFamilyTag() != EditedFamily)
    {
        Edit(GetEntity());
        return;
    }
    const bool bForce = bForcePreviewRebuild;
    bForcePreviewRebuild = false;
    bRefreshPreview = false;
    ReconcileSelection();
    UpdatePreviewElements();
    OnPreviewChanged.ExecuteIfBound(bForce);
}

void FEntityPresenter::RefreshAssets()
{
    ReloadEntities(true);
    ReloadPalette(true);
    bForcePreviewRebuild = true;
    bRefreshPreview = true;
}

void FEntityPresenter::ReloadEntities(bool bRescan)
{
    bReloadEntities = false;
    const FDungeonAssetList Query = UDungeonCraftAssetSubsystem::Get().FindEntities(bRescan);
    EntityDirectory = Query.Directory;
    QueryError = Query.Error;
    Entities = FEntityAssetEditor::ReadItems(Query.Assets);
    OnLibraryChanged.ExecuteIfBound();
}

void FEntityPresenter::ReloadPalette(bool bRescan)
{
    bReloadPalette = false;
    Palette->SetLibrary(UDungeonCraftAssetSubsystem::Get().FindElements(bRescan));
    OnPaletteChanged.Broadcast(Palette->GetLibrary());
}

bool FEntityPresenter::MatchesContext(const FTransactionContext& Context, const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const
{
    return Objects.ContainsByPredicate([this](const auto& Entry) { return Entry.Key && Entry.Key == GetEntity(); });
}

void FEntityPresenter::PostUndo(bool bSuccess)
{
    if (!bSuccess)
    {
        return;
    }
    Selection.Reset();
    ReconcileSelection();
    bReloadEntities = true;
    bRefreshPreview = true;
    if (GetEntity())
    {
        OnInspectorChanged.ExecuteIfBound();
    }
}

void FEntityPresenter::PostRedo(bool bSuccess) { PostUndo(bSuccess); }

FText FEntityPresenter::GetName() const
{
    return FEntityAssetMetadata::GetName(GetEntity());
}

FText FEntityPresenter::CreateEntity(const FString& Name, FGameplayTag TypeTag, EDungeonRoomMode RoomMode)
{
    UDungeonEntity* Entity = FEntityAssetEditor::CreateEntity(Name, EntityDirectory, TypeTag, RoomMode, StatusText);
    if (!Entity) { return StatusText; }
    Edit(Entity, INDEX_NONE, true);
    return FText::GetEmpty();
}

void FEntityPresenter::SaveEntity()
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    if (FEntityAssetEditor::SaveEntityWithDialog(*GetEntity(), StatusText))
    {
        StatusText = FText::FromString(TEXT("Entity saved."));
    }
    bReloadEntities = true;
}

void FEntityPresenter::DuplicateEntity()
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    if (UDungeonEntity* Copy = FEntityAssetEditor::DuplicateEntity(*GetEntity(), StatusText))
    {
        Edit(Copy, INDEX_NONE, true);
    }
}

void FEntityPresenter::DeleteEntity()
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    const FAssetData Asset(GetEntity());
    const int32 PreviousPart = PartIndex;
    const FName PreviousGroup = Group;
    const TArray<int32> PreviousSelection = Selection;
    bool bDeleted;
    FText Error;
    {
        TGuardValue<bool> Guard(bDeleting, true);
        EditedEntity.Reset();
        Selection.Reset();
        Group = NAME_None;
        PartIndex = INDEX_NONE;
        UpdatePreviewElements();
        OnEntityChanged.ExecuteIfBound(true);
        bDeleted = FEntityAssetEditor::DeleteEntityWithDialog(Asset, Error);
    }
    if (!bDeleted)
    {
        if (UDungeonEntity* PreviousEntity = Cast<UDungeonEntity>(Asset.GetAsset()))
        {
            EditedEntity.Reset(PreviousEntity);
            PartIndex = PreviousPart;
            Group = PreviousGroup;
            Selection = PreviousSelection;
            ReconcileSelection();
            UpdatePreviewElements();
            OnEntityChanged.ExecuteIfBound(true);
            OnGroupChanged.ExecuteIfBound(Group);
        }
    }
    if (!GetEntity()) { OnEntityChanged.ExecuteIfBound(false); }
    ReloadEntities();
    StatusText = bDeleted ? FText::FromString(TEXT("Entity deleted.")) : Error;
}

FText FEntityPresenter::Rename(const FString& Name)
{
    if (!HasEntity() || Name == GetName().ToString()) { return FText::GetEmpty(); }
    BeforeEdit.ExecuteIfBound();
    if (!FEntityAssetEditor::RenameEntity(*GetEntity(), Name, EntityDirectory, StatusText)) { return StatusText; }
    bReloadEntities = true;
    return FText::GetEmpty();
}

void FEntityPresenter::OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
    if (!Object)
    {
        return;
    }
    if (Object->IsA<UDungeonCraftEditorSettings>())
    {
        bReloadEntities = true;
        bReloadPalette = true;
        return;
    }
    const FName PropertyName = Event.MemberProperty ? Event.MemberProperty->GetFName() : Event.GetPropertyName();
    if (const UDungeonElement* Element = Cast<UDungeonElement>(Object))
    {
        if (!Element->IsAsset()) { return; }
        const bool bMetadataChanged = PropertyName.IsNone() || PropertyName == GET_MEMBER_NAME_CHECKED(UDungeonElement, DisplayName)
            || PropertyName == GET_MEMBER_NAME_CHECKED(UDungeonElement, WallShape)
            || PropertyName == GET_MEMBER_NAME_CHECKED(UDungeonElement, Tags);
        bReloadPalette |= bMetadataChanged && UDungeonCraftAssetSubsystem::IsLibraryElement(FAssetData(Element));
        if (PreviewElements.Contains(FSoftObjectPath(Element)))
        {
            bForcePreviewRebuild = true;
            bRefreshPreview = true;
        }
    }
    else if (Object->IsA<UDungeonEntity>())
    {
        if (!Object->IsAsset() && Object != GetEntity()) { return; }
        const bool bNameChanged = PropertyName.IsNone() || PropertyName == GET_MEMBER_NAME_CHECKED(UDungeonEntity, DisplayName);
        bReloadEntities |= bNameChanged
            || PropertyName == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Tags)
            || (PropertyName != GET_MEMBER_NAME_CHECKED(UDungeonEntity, Decorations) && Entities.ContainsByPredicate(
                [Object](const auto& Item) { return Item->bHasPreview && Item->Asset.FastGetAsset() == Object; }));
        if (Object == GetEntity())
        {
            bRefreshPreview = true;
            StatusText = FText::GetEmpty();
            if (bNameChanged)
            {
                OnNameChanged.ExecuteIfBound();
            }
            OnPreviewInvalidated.ExecuteIfBound();
        }
    }
}

void FEntityPresenter::OnEntitiesChanged(const FDungeonAssetChange& Change)
{
    bReloadEntities |= Change.bAffectsDirectory;
    const FSoftObjectPath Path = Change.Asset.GetSoftObjectPath();
    const bool bEditedEntity = Path == FSoftObjectPath(GetEntity());
    if (bEditedEntity && !Change.OldPath.IsEmpty()) { OnNameChanged.ExecuteIfBound(); }
    bRefreshPreview |= bEditedEntity;
}

void FEntityPresenter::OnElementsChanged(const FDungeonAssetChange& Change)
{
    bReloadPalette |= Change.bAffectsDirectory;
    if (PreviewElements.Contains(Change.Asset.GetSoftObjectPath())
        || (!Change.OldPath.IsEmpty() && PreviewElements.Contains(FSoftObjectPath(Change.OldPath))))
    {
        bForcePreviewRebuild = true;
        bRefreshPreview = true;
    }
}

void FEntityPresenter::OnFilesLoaded()
{
    bReloadEntities = true;
    bReloadPalette = true;
    bRefreshPreview = true;
}

const FDungeonElementPlacement* FEntityPresenter::GetRuleSlot(EDungeonEntityElementSlot Slot) const
{
    if (!GetEntity()) { return nullptr; }
    UDungeonEntity& Entity = *GetEntity();
    if (Entity.GetFamilyTag() == DungeonCraftTag_EntityDoor)
    {
        if (Slot == EDungeonEntityElementSlot::Floor) { return &Entity.DoorRules.Floor; }
        if (Slot == EDungeonEntityElementSlot::Door) { return &Entity.DoorRules.Door; }
    }
    if (Entity.GetFamilyTag() == DungeonCraftTag_EntityRoom) { return FEntityPartSlots::GetRoomPart(Entity.RoomParts, Slot); }
    return nullptr;
}

void FEntityPresenter::SetRuleElement(const FAssetData& Asset, EDungeonEntityElementSlot Slot, UWorld* World)
{
    EditRuleElement(Asset, Slot, World, false);
}

int32 FEntityPresenter::GetRoomFloorCount() const
{
    return HasEntity() ? GetEntity()->RoomParts.Floors.Num() : 0;
}

bool FEntityPresenter::IsRoomFloorSelected(const FAssetData& Asset) const
{
    const FSoftObjectPath Path = Asset.GetSoftObjectPath();
    return HasEntity() && GetEntity()->RoomParts.Floors.ContainsByPredicate([&Path](const FDungeonElementPlacement& Floor)
        { return IsValid(Floor.Element.Get()) && FSoftObjectPath(Floor.Element.Get()) == Path; });
}

void FEntityPresenter::ToggleDecoration(IPropertyHandle& Property, FGameplayTag RequiredTag, const FAssetData& Asset, bool bClearAll)
{
    if (!HasEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    FEntityEdit::ToggleDecoration(Property, RequiredTag, Asset, bClearAll, StatusText);
}

void FEntityPresenter::ToggleRoomFloor(const FAssetData& Asset, UWorld* World)
{
    EditRuleElement(Asset, EDungeonEntityElementSlot::Floor, World, true);
}

void FEntityPresenter::EditRuleElement(const FAssetData& Asset, EDungeonEntityElementSlot Slot, UWorld* World, bool bToggleRoomFloor)
{
    if (!GetEntity()) { return; }
    BeforeEdit.ExecuteIfBound();
    if (!FEntityPartSlots::SetRuleElement(*GetEntity(), World, Slot, Asset, StatusText, bToggleRoomFloor)) { return; }
    bForcePreviewRebuild = true;
}

void FEntityPresenter::SetCellSize(int32 Size)
{
    if (!HasEntity() || !GetEntity()->IsManualRoom()) { return; }
    BeforeEdit.ExecuteIfBound();
    FEntityEdit::SetCellSize(*GetEntity(), Size, StatusText);
}

void FEntityPresenter::SetRectangleElement(const FAssetData& Asset, UWorld* World)
{
    if (!HasEntity() || !GetEntity()->IsManualRoom() || !Asset.IsValid()) { return; }
    EDungeonEntityElementSlot Slot;
    if (FEntityPartSlots::FindRoomSlot(Asset, Slot, StatusText))
    {
        SetRuleElement(Asset, Slot, World);
    }
}

void FEntityPresenter::ApplyRectangle(const FIntRect& Cells, double Height, bool bErase, FText& Error)
{
    if (!HasEntity() || !GetEntity()->IsManualRoom()) { return; }
    BeforeEdit.ExecuteIfBound();
    TArray<int32> Added;
    if (FRoomBrush::Apply(*GetEntity(), Cells, Height, Group, bErase, Added, Error))
    {
        Selection = MoveTemp(Added);
        RefreshPreview();
    }
}

void FEntityPresenter::SetPreviewSeed(int32 Seed)
{
    if (HasEntity()) { FEntityEdit::SetPreviewSeed(*GetEntity(), Seed); }
}

bool FEntityPresenter::IsPropertyReadOnly(FName Name) const
{
    if (!GetEntity()) { return true; }
    const bool bCorridorWidth = Name == GET_MEMBER_NAME_CHECKED(FDungeonCorridorRules, Width)
        && GetEntity()->GetFamilyTag() == DungeonCraftTag_EntityCorridor;
    if (bCorridorWidth) { return FEntityEdit::HasCorridorGeometry(*GetEntity()); }
    if (Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellSize))
    {
        return !FEntityEdit::GetCellSizeError(*GetEntity()).IsEmpty();
    }
    return false;
}

void FEntityPresenter::SetGroup(FName NewGroup)
{
    if (Group == NewGroup) { return; }
    BeforeEdit.ExecuteIfBound();
    Group = NewGroup;
    OnGroupChanged.ExecuteIfBound(Group);
}

bool FEntityPresenter::ValidateGroupName(const FString& Name, bool bRename, FName OldGroup, FText& Error) const
{
    if (!CanEditPlacements())
    {
        Error = FText::FromString(TEXT("No editable layout selected."));
        return false;
    }
    return FEntityEdit::ValidateGroupName(*GetEntity(), PartIndex, Name, bRename, OldGroup, Error);
}

bool FEntityPresenter::EditGroup(FName NewGroup, bool bRename, FName OldGroup, FText& Error)
{
    if (!CanEditPlacements()) { return false; }
    BeforeEdit.ExecuteIfBound();
    if (!FEntityEdit::EditGroup(*GetEntity(), PartIndex, NewGroup, bRename, OldGroup, Error)) { return false; }
    if (!bRename || Group == OldGroup) { SetGroup(NewGroup); }
    return true;
}

bool FEntityPresenter::RemoveGroup()
{
    if (!CanEditPlacements() || Group.IsNone()) { return false; }
    BeforeEdit.ExecuteIfBound();
    if (!FEntityEdit::RemoveGroup(*GetEntity(), PartIndex, Group)) { return false; }
    SetGroup(NAME_None);
    return true;
}

bool FEntityPresenter::AssignGroup(const TArray<int32>& Indices, FName TargetGroup)
{
    if (!CanEditPlacements()) { return false; }
    BeforeEdit.ExecuteIfBound();
    return FEntityEdit::AssignGroup(*GetEntity(), PartIndex, Indices, TargetGroup);
}
