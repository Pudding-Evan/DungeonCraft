#include "Services/Entities/EntityEdit.h"

#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "ScopedTransaction.h"
#include "PropertyHandle.h"

bool FEntityEdit::BuildPreview(const UDungeonEntity& Source, FDungeonEntityInstanceData& Result, FText& Error)
{
    return Source.BuildPreview(Source.PreviewSeed, Result, Error);
}

void FEntityEdit::NotifyPropertyChanged(UDungeonEntity& Entity, FName PropertyName, EPropertyChangeType::Type ChangeType)
{
    Entity.MarkPackageDirty();
    FPropertyChangedEvent Event(FindFProperty<FProperty>(UDungeonEntity::StaticClass(), PropertyName), ChangeType);
    Entity.PostEditChangeProperty(Event);
}

bool FEntityEdit::CanEditPlacements(const UDungeonEntity* Entity, int32 Part)
{
    if (!IsValid(Entity)) { return false; }
    return Part == INDEX_NONE ? Entity->IsManualRoom()
        : Entity->GetFamilyTag() == DungeonCraftTag_EntityCorridor && Part >= 0 && Part < FDungeonCorridorRules::PartCount;
}

bool FEntityEdit::MakePlacement(UDungeonElement& Element, const FTransform& Transform, FName Group,
    FDungeonElementPlacement& Placement, FText& Error)
{
    if (!Element.ValidateConfiguration(Error)) { return false; }
    if (!Transform.IsValid())
    {
        Error = FText::FromString(TEXT("Set a valid placement transform."));
        return false;
    }
    Placement = FDungeonElementPlacement();
    Placement.Element = &Element;
    Placement.GroupName = Group;
    Placement.LocalTransform = Transform;
    return true;
}

void FEntityEdit::NotifyPlacementsChanged(UDungeonEntity& Entity, int32 Part, EPropertyChangeType::Type ChangeType)
{
    const FName Property = Part == INDEX_NONE ? GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements) : GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor);
    NotifyPropertyChanged(Entity, Property, ChangeType);
}

int32 FEntityEdit::AddPlacement(UDungeonEntity& Entity, int32 Part, UDungeonElement& Element,
    const FTransform& Transform, FName Group, FText& Error)
{
    FDungeonElementPlacement Placement;
    if (!MakePlacement(Element, Transform, Group, Placement, Error)) { return INDEX_NONE; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Add Entity Element")));
    Entity.Modify();
    FDungeonEntityGrid::RepaintPlacementCells(Placement, Entity.CellSize, Entity.GetCellOverrides(Part));
    const int32 Index = Entity.GetPlacements(Part).Add(MoveTemp(Placement));
    NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ArrayAdd);
    return Index;
}

bool FEntityEdit::RemovePlacements(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices)
{
    TArray<FDungeonElementPlacement>& Placements = Entity.GetPlacements(Part);
    TArray<int32> Removed;
    for (int32 Index : Indices)
    {
        if (Placements.IsValidIndex(Index)) { Removed.AddUnique(Index); }
    }
    if (Removed.IsEmpty()) { return false; }
    Removed.Sort(TGreater<int32>());
    const FScopedTransaction Transaction(FText::FromString(TEXT("Remove Entity Elements")));
    Entity.Modify();
    for (int32 Index : Removed)
    {
        FDungeonEntityGrid::RepaintPlacementCells(Placements[Index], Entity.CellSize, Entity.GetCellOverrides(Part));
        Placements.RemoveAt(Index);
    }
    NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ArrayRemove);
    return true;
}

TArray<int32> FEntityEdit::DuplicatePlacements(UDungeonEntity& Entity, int32 Part,
    const TArray<int32>& Indices, FText& Error)
{
    Error = FText::GetEmpty();
    if (Entity.CellSize < 1 || Entity.CellSize > 10000)
    {
        Error = FText::FromString(TEXT("Cell Size must be between 1 and 10000 cm."));
        return {};
    }
    TArray<FDungeonElementPlacement>& Placements = Entity.GetPlacements(Part);
    TArray<int32> Sources;
    for (int32 Index : Indices)
    {
        if (Placements.IsValidIndex(Index)) { Sources.AddUnique(Index); }
    }
    if (Sources.IsEmpty()) { return {}; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Duplicate Entity Elements")));
    Entity.Modify();
    TArray<int32> Duplicates;
    for (int32 Index : Sources)
    {
        FDungeonElementPlacement Copy = Placements[Index];
        Copy.LocalTransform.AddToTranslation(FVector(Entity.CellSize, 0, 0));
        Copy.DetachFromRoomBrush();
        FDungeonEntityGrid::RepaintPlacementCells(Copy, Entity.CellSize, Entity.GetCellOverrides(Part));
        Duplicates.Add(Placements.Add(MoveTemp(Copy)));
    }
    NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ArrayAdd);
    return Duplicates;
}

void FEntityEdit::ApplyPlacementDetails(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices,
    const TArray<FDungeonElementPlacement*>& Values, EPropertyChangeType::Type ChangeType)
{
    auto& Placements = Entity.GetPlacements(Part);
    if (Values.Num() != Indices.Num() || Indices.ContainsByPredicate([&Placements](int32 Index)
        { return !Placements.IsValidIndex(Index); })) { return; }

    bool bChanged = false;
    for (int32 Slot = 0; Slot < Indices.Num(); ++Slot)
    {
        FDungeonElementPlacement& Target = Placements[Indices[Slot]];
        FDungeonElementPlacement& Value = *Values[Slot];
        if (!Value.LocalTransform.IsValid()) { Value.LocalTransform = Target.LocalTransform; }
        if (Target.LocalTransform.Equals(Value.LocalTransform, 0.0) && Target.TypeTagOverride == Value.TypeTagOverride) { continue; }
        auto& Edits = Entity.GetCellOverrides(Part);
        FDungeonEntityGrid::RepaintPlacementCells(Target, Entity.CellSize, Edits);
        Target.LocalTransform = Value.LocalTransform;
        Target.TypeTagOverride = Value.TypeTagOverride;
        FDungeonEntityGrid::RepaintPlacementCells(Target, Entity.CellSize, Edits);
        Target.DetachFromRoomBrush();
        bChanged = true;
    }
    if (bChanged) { NotifyPlacementsChanged(Entity, Part, ChangeType); }
}

bool FEntityEdit::ValidateGroupName(const UDungeonEntity& Entity, int32 Part, const FString& Name,
    bool bRename, FName OldGroup, FText& Error)
{
    Error = FText::GetEmpty();
    if (Name.IsEmpty() || Name.Len() > 64 || Name.Contains(TEXT("\n")) || Name.Contains(TEXT("\r")))
    {
        Error = FText::FromString(TEXT("Enter a group name with 1-64 characters."));
        return false;
    }
    const FName NewGroup(*Name);
    const bool bAlreadyUsed = Entity.GetPlacementGroups(Part).Contains(NewGroup)
        || Entity.GetPlacements(Part).ContainsByPredicate([NewGroup](const auto& Placement) { return Placement.GroupName == NewGroup; });
    if (NewGroup.IsNone() || Name.Equals(TEXT("Ungrouped"), ESearchCase::IgnoreCase)
        || (bAlreadyUsed && (!bRename || NewGroup != OldGroup)))
    {
        Error = FText::FromString(TEXT("This group name is already used or is not valid."));
        return false;
    }
    return true;
}

bool FEntityEdit::EditGroup(UDungeonEntity& Entity, int32 Part,
    FName NewGroup, bool bRename, FName OldGroup, FText& Error)
{
    if (!ValidateGroupName(Entity, Part, NewGroup.ToString(), bRename, OldGroup, Error)) { return false; }
    if (bRename && NewGroup == OldGroup) { return false; }
    const FScopedTransaction Transaction(FText::FromString(bRename ? TEXT("Rename Element Group") : TEXT("New Element Group")));
    Entity.Modify();
    if (bRename)
    {
        const int32 GroupIndex = Entity.GetPlacementGroups(Part).IndexOfByKey(OldGroup);
        if (GroupIndex != INDEX_NONE) { Entity.GetPlacementGroups(Part)[GroupIndex] = NewGroup; }
        for (auto& Placement : Entity.GetPlacements(Part))
        {
            if (Placement.GroupName == OldGroup) { Placement.GroupName = NewGroup; }
        }
    }
    Entity.GetPlacementGroups(Part).AddUnique(NewGroup);
    NotifyPropertyChanged(Entity, Part == INDEX_NONE ? GET_MEMBER_NAME_CHECKED(UDungeonEntity, PlacementGroups)
        : GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor));
    if (bRename && Part == INDEX_NONE) { NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ValueSet); }
    return true;
}

bool FEntityEdit::RemoveGroup(UDungeonEntity& Entity, int32 Part, FName Group)
{
    if (Group.IsNone()) { return false; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Remove Element Group")));
    Entity.Modify();
    Entity.GetPlacementGroups(Part).Remove(Group);
    for (auto& Placement : Entity.GetPlacements(Part))
    {
        if (Placement.GroupName == Group) { Placement.GroupName = NAME_None; }
    }
    NotifyPropertyChanged(Entity, Part == INDEX_NONE ? GET_MEMBER_NAME_CHECKED(UDungeonEntity, PlacementGroups)
        : GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor));
    if (Part == INDEX_NONE) { NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ValueSet); }
    return true;
}

bool FEntityEdit::AssignGroup(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices, FName Group)
{
    TArray<FDungeonElementPlacement>& Placements = Entity.GetPlacements(Part);
    TArray<int32> Changes = Indices;
    Changes.RemoveAll([&Placements, Group](int32 Index)
        { return !Placements.IsValidIndex(Index) || Placements[Index].GroupName == Group; });
    if (Changes.IsEmpty()) { return false; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Move Elements to Group")));
    Entity.Modify();
    for (int32 Index : Changes) { Placements[Index].GroupName = Group; }
    NotifyPlacementsChanged(Entity, Part, EPropertyChangeType::ValueSet);
    return true;
}

static FDungeonEntityOpening FindRoomOpeningAt(const FDungeonOpeningRules& Rules, const TSet<FIntPoint>& Walk,
    const FVector2D& Point, int32 Width)
{
    const FIntPoint Cell(FMath::FloorToInt(Point.X), FMath::CeilToInt(Point.Y));
    const FIntPoint Directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    FDungeonEntityOpening Best;
    double BestDistance = 1.1;
    for (const FIntPoint Direction : Directions)
    {
        const FIntPoint Span(FMath::Abs(Direction.Y), FMath::Abs(Direction.X));
        const FIntPoint Inside = Walk.Contains(Cell) ? Cell : Cell - Direction;
        for (int32 Offset = 0; Offset < Width; ++Offset)
        {
            const auto Candidate = Rules.MakeOpening(Inside - Span * Offset, Direction, Width);
            bool bOnEdge = Candidate.HasValidGeometry();
            for (int32 Index = 0; bOnEdge && Index < Width; ++Index)
            {
                bOnEdge = Walk.Contains(Candidate.GetInsideCell(Index)) && !Walk.Contains(Candidate.GetOutsideCell(Index));
            }
            if (!bOnEdge) { continue; }
            const double Distance = (FVector2D(Candidate.GetCenterTwice()) * 0.5 - Point).Size();
            if (Distance < BestDistance)
            {
                Best = Candidate;
                BestDistance = Distance;
            }
        }
    }
    return Best;
}

bool FEntityEdit::AddRoomOpening(UDungeonEntity& Entity, const FVector2D& GridPoint, int32 Width, FText& Error)
{
    Error = FText::GetEmpty();
    if (!Entity.IsManualRoom() || !Entity.OpeningRules.IsValid())
    {
        Error = FText::FromString(TEXT("Choose a manual room and configure Opening Rules with a Tag and Allowed Tags."));
        return false;
    }
    if (Width < 1 || Width > 64)
    {
        Error = FText::FromString(TEXT("Set an opening width between 1 and 64 cells."));
        return false;
    }
    if (GridPoint.ContainsNaN() || GridPoint.GetAbsMax() >= FDungeonCellSet::MaxCoordinate)
    {
        Error = FText::FromString(TEXT("Click an edge inside the room grid."));
        return false;
    }
    FDungeonEntityGrid Grid;
    if (!Entity.BuildEditedGrid(INDEX_NONE, Grid, Error)) { return false; }
    const auto Opening = FindRoomOpeningAt(Entity.OpeningRules, Grid.WalkCells.Positions, GridPoint, Width);
    if (Opening.Outward == FIntPoint::ZeroValue)
    {
        Error = FText::FromString(TEXT("Click a straight walk-cell edge."));
        return false;
    }
    TArray<FDungeonEntityOpening> Pending = Entity.Openings;
    Pending.Add(Opening);
    if (!FDungeonEntityBuilder::ValidateOpenings(Grid.WalkCells, Pending, Error)) { return false; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Add Opening Marker")));
    Entity.Modify();
    Entity.Openings = MoveTemp(Pending);
    NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, Openings), EPropertyChangeType::ArrayAdd);
    return true;
}

bool FEntityEdit::RemoveRoomOpening(UDungeonEntity& Entity, int32 Index, FText& Error)
{
    Error = FText::GetEmpty();
    if (!Entity.IsManualRoom() || !Entity.Openings.IsValidIndex(Index))
    {
        Error = FText::FromString(TEXT("Choose an opening marker on a manual room."));
        return false;
    }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Remove Opening Marker")));
    Entity.Modify();
    Entity.Openings.RemoveAt(Index);
    NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, Openings), EPropertyChangeType::ArrayRemove);
    return true;
}

bool FEntityEdit::HasCorridorGeometry(const UDungeonEntity& Entity)
{
    for (const FDungeonCorridorPart& Part : Entity.Corridor.Parts)
    {
        if (!Part.Placements.IsEmpty() || !Part.CellOverrides.IsEmpty()) { return true; }
    }
    return false;
}

FText FEntityEdit::GetCellSizeError(const UDungeonEntity& Entity)
{
    if (Entity.GetFamilyTag() == DungeonCraftTag_EntityCorridor && HasCorridorGeometry(Entity))
    {
        return FText::FromString(TEXT("Clear the corridor parts before changing cell size."));
    }
    const FDungeonRoomParts& Parts = Entity.RoomParts;
    if (!Parts.Floors.IsEmpty() || Parts.Wall1m.Element || Parts.Wall2m.Element || Parts.Corner.Element || Parts.InnerCorner.Element
        || Entity.DoorRules.Floor.Element || Entity.DoorRules.Door.Element)
    {
        return FText::FromString(TEXT("Clear the piece slots before changing cell size."));
    }
    if (Entity.IsManualRoom())
    {
        if (Entity.Placements.ContainsByPredicate([](const FDungeonElementPlacement& Item) { return Item.RoomBrushHeight.IsSet(); }))
        {
            return FText::FromString(TEXT("Remove the Room Brush placements before changing cell size."));
        }
        if (!Entity.Openings.IsEmpty())
        {
            return FText::FromString(TEXT("Clear opening markers before changing cell size."));
        }
    }
    return FText::GetEmpty();
}

bool FEntityEdit::SetCellSize(UDungeonEntity& Entity, int32 Value, FText& Error)
{
    const int32 NewSize = FMath::Clamp(Value, 1, 10000);
    if (Entity.CellSize == NewSize) { return false; }
    Error = GetCellSizeError(Entity);
    if (!Error.IsEmpty()) { return false; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Change Entity Cell Size")));
    Entity.Modify();
    for (int32 Part = INDEX_NONE; Part < FDungeonCorridorRules::PartCount; ++Part) { Entity.GetCellOverrides(Part).Reset(); }
    Entity.CellSize = NewSize;
    NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellSize));
    return true;
}

void FEntityEdit::SetPreviewSeed(UDungeonEntity& Entity, int32 Seed)
{
    Seed = FMath::Max(1, Seed);
    if (Entity.PreviewSeed == Seed) { return; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Set Preview Seed")));
    Entity.Modify();
    Entity.PreviewSeed = Seed;
    NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, PreviewSeed));
}

void FEntityEdit::ToggleDecoration(IPropertyHandle& Property, FGameplayTag RequiredTag,
    const FAssetData& Asset, bool bClearAll, FText& Error)
{
    void* Address = nullptr;
    TArray<UObject*> Owners;
    Property.GetOuterObjects(Owners);
    if (Owners.Num() != 1 || Property.IsEditConst() || Property.GetValueData(Address) != FPropertyAccess::Success) { return; }
    auto& Choices = *static_cast<FDungeonDecorationList*>(Address);
    auto* Element = Asset.IsValid() ? Cast<UDungeonElement>(Asset.GetAsset()) : nullptr;
    const bool bRemove = Choices.Contains(Element);
    if (Asset.IsValid())
    {
        if (!Element || (!bRemove && !Element->Tags.HasTag(RequiredTag)))
        {
            Error = FText::Format(FText::FromString(TEXT("Choose a decoration element under {0}.")), FText::FromName(RequiredTag.GetTagName()));
            return;
        }
        if (!bRemove && !Element->ValidateConfiguration(Error)) { return; }
    }
    else if (bClearAll ? Choices.IsEmpty() : !bRemove) { return; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Edit decorations")));
    Owners[0]->Modify();
    Property.NotifyPreChange();
    if (bClearAll) { Choices.Reset(); }
    else if (bRemove) { Choices.Remove(Element); }
    else { Choices.Add(Element); }
    Owners[0]->MarkPackageDirty();
    Property.NotifyPostChange(EPropertyChangeType::ValueSet);
    Property.NotifyFinishedChangingProperties();
    Error = FText::GetEmpty();
}
