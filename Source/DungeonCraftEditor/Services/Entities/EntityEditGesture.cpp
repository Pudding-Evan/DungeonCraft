#include "Services/Entities/EntityEditGesture.h"

#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Services/Entities/EntityEdit.h"

FEntityEditGesture::FEntityEditGesture(UDungeonEntity& Target, int32 Part)
    : Entity(&Target), PartIndex(Part)
{
}

void FEntityEditGesture::BeginWrite(const TCHAR* Description)
{
    if (!Transaction)
    {
        Transaction = MakeUnique<FScopedTransaction>(FText::FromString(Description));
        Entity->Modify(false);
    }
}

bool FEntityEditGesture::FinishTransaction(bool bCommit, FName RoomProperty, EPropertyChangeType::Type ChangeType)
{
    if (!Transaction) { return false; }
    if (bCommit)
    {
        const FName Property = PartIndex == INDEX_NONE ? RoomProperty : GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor);
        FEntityEdit::NotifyPropertyChanged(*Entity.Get(), Property, ChangeType);
    }
    else { Transaction->Cancel(); }
    Transaction.Reset();
    return bCommit;
}

FEntityPlacementStroke::FEntityPlacementStroke(UDungeonEntity& Target, int32 Part)
    : FEntityEditGesture(Target, Part)
{
}

bool FEntityPlacementStroke::Paint(UDungeonElement& Element, const FTransform& Transform, FName Group, FText& Error)
{
    FDungeonElementPlacement Placement;
    if (!FEntityEdit::MakePlacement(Element, Transform, Group, Placement, Error)) { return false; }
    auto& Edits = Entity->GetCellOverrides(PartIndex);
    if (!HasTransaction())
    {
        FirstIndex = Entity->GetPlacements(PartIndex).Num();
        InitialCellEdits = Edits;
    }
    BeginWrite(TEXT("Paint Entity Elements"));
    FDungeonEntityGrid::RepaintPlacementCells(Placement, Entity->CellSize, Edits);
    Entity->GetPlacements(PartIndex).Add(MoveTemp(Placement));
    return true;
}

bool FEntityPlacementStroke::Finish(bool bCancel, TArray<int32>& Selection)
{
    if (!HasTransaction()) { return false; }
    auto& Placements = Entity->GetPlacements(PartIndex);
    const bool bAdded = Placements.Num() > FirstIndex;
    if (bAdded && bCancel)
    {
        Placements.SetNum(FirstIndex);
        Entity->GetCellOverrides(PartIndex) = MoveTemp(InitialCellEdits);
    }
    if (bAdded && !bCancel)
    {
        Selection.Reset();
        for (int32 Index = FirstIndex; Index < Placements.Num(); ++Index) { Selection.Add(Index); }
    }
    return FinishTransaction(bAdded && !bCancel, GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements), EPropertyChangeType::ArrayAdd);
}

FEntityGridStroke::FEntityGridStroke(UDungeonEntity& Target, int32 Part)
    : FEntityEditGesture(Target, Part), InitialOverrides(Target.GetCellOverrides(Part))
{
    FText Error;
    Target.BuildAutomaticGrid(Part, AutomaticGrid, Error);
}

bool FEntityGridStroke::Paint(FIntPoint Cell, EDungeonGridLayer Layer, const FDungeonEntityGrid& Grid, FText& Error)
{
    Error = FText::GetEmpty();
    auto& Overrides = Entity->GetCellOverrides(PartIndex);
    if (Grid.GetLayer(Cell) == Layer) { return false; }
    if (PartIndex != INDEX_NONE && (Layer == EDungeonGridLayer::Walk || Grid.WalkCells.Positions.Contains(Cell)))
    {
        Error = FText::FromString(TEXT("This part has a fixed walk area."));
        return false;
    }
    if (!FDungeonCellSet::IsInBounds(Cell))
    {
        Error = FText::FromString(TEXT("Cell coordinates exceed the logical grid limits."));
        return false;
    }
    const FDungeonCellSet* Target = Grid.GetCells(Layer);
    if (Target && Target->Positions.Num() >= FDungeonCellSet::MaxCells && !Target->Positions.Contains(Cell))
    {
        Error = FText::FromString(TEXT("Cell limit reached."));
        return false;
    }

    BeginWrite(TEXT("Edit Entity Cells"));
    if (AutomaticGrid.GetLayer(Cell) == Layer) { Overrides.Remove(Cell); }
    else { Overrides.Add(Cell, Layer); }
    return true;
}

bool FEntityGridStroke::Finish(bool bCancel, FText& Error)
{
    if (!HasTransaction()) { return false; }
    auto& Overrides = Entity->GetCellOverrides(PartIndex);
    const bool bChanged = !Overrides.OrderIndependentCompareEqual(InitialOverrides);
    if (bCancel) { Overrides = MoveTemp(InitialOverrides); }
    else if (bChanged)
    {
        FDungeonEntityGrid Grid;
        if (!Entity->BuildEditedGrid(PartIndex, Grid, Error))
        {
            Overrides = MoveTemp(InitialOverrides);
            return FinishTransaction(false, NAME_None);
        }
        if (Entity->IsManualRoom()) { FDungeonEntityBuilder::ValidateOpenings(Grid.WalkCells, Entity->Openings, Error); }
    }
    return FinishTransaction(bChanged && !bCancel, GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellOverrides));
}

FEntityTransformDrag::FEntityTransformDrag(UDungeonEntity& Target, int32 Part, const TArray<int32>& Selection)
    : FEntityEditGesture(Target, Part)
{
    const auto& Placements = Target.GetPlacements(Part);
    for (int32 Index : Selection)
    {
        if (Placements.IsValidIndex(Index)) { StartTransforms.Add(Index, Placements[Index].LocalTransform); }
    }
}

bool FEntityTransformDrag::SetTransform(int32 Index, const FTransform& Transform)
{
    auto& Placements = Entity->GetPlacements(PartIndex);
    if (!StartTransforms.Contains(Index) || !Placements.IsValidIndex(Index) || Placements[Index].LocalTransform.Equals(Transform, 0.0)) { return false; }
    auto& Edits = Entity->GetCellOverrides(PartIndex);
    if (!HasTransaction()) { InitialCellEdits = Edits; }
    BeginWrite(TEXT("Transform Entity Elements"));
    Placements[Index].LocalTransform = Transform;
    if (!InitialCellEdits.IsEmpty())
    {
        // A drag repaints its starting and current footprints. Passing over another cell leaves its value intact.
        Edits = InitialCellEdits;
        for (const auto& Pair : StartTransforms)
        {
            const auto& Current = Placements[Pair.Key];
            if (Current.LocalTransform.Equals(Pair.Value, 0.0)) { continue; }
            auto Original = Current;
            Original.LocalTransform = Pair.Value;
            FDungeonEntityGrid::RepaintPlacementCells(Original, Entity->CellSize, Edits);
            FDungeonEntityGrid::RepaintPlacementCells(Current, Entity->CellSize, Edits);
        }
    }
    return true;
}

bool FEntityTransformDrag::Finish(bool bCancel)
{
    if (!HasTransaction()) { return false; }
    bool bChanged = false;
    TArray<FDungeonElementPlacement>& Placements = Entity->GetPlacements(PartIndex);
    for (const auto& Pair : StartTransforms)
    {
        if (!Placements.IsValidIndex(Pair.Key)) { continue; }
        FDungeonElementPlacement& Placement = Placements[Pair.Key];
        const bool bMoved = !Placement.LocalTransform.Equals(Pair.Value, 0.0);
        bChanged |= bMoved;
        if (bCancel) { Placement.LocalTransform = Pair.Value; }
        else if (bMoved) { Placement.DetachFromRoomBrush(); }
    }
    if (bCancel) { Entity->GetCellOverrides(PartIndex) = MoveTemp(InitialCellEdits); }
    return FinishTransaction(bChanged && !bCancel, GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements));
}
