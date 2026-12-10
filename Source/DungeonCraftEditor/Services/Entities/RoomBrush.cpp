#include "Services/Entities/RoomBrush.h"

#include "Services/Entities/EntityEdit.h"

#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "ScopedTransaction.h"

static bool DungeonRoomBrushOwnsPlacement(const FDungeonElementPlacement& Placement, double Height, FName Group)
{
    return Placement.GroupName == Group && Placement.RoomBrushHeight.IsSet() && Placement.RoomBrushHeight.GetValue() == Height;
}

static bool DungeonRoomBrushBuildBoundary(const UDungeonEntity& Entity,
    const TArray<FDungeonEntityOpening>& Openings, FDungeonRoomBrushLayout& Layout, FText& Error)
{
    FDungeonEntityBuilder::GetWallNeighbors(Layout.FloorCells, Layout.WallNeighbors);
    TArray<FDungeonEntityOpening> Relevant;
    for (const FDungeonEntityOpening& Opening : Openings)
    {
        if (!Opening.HasValidGeometry())
        {
            Error = FText::FromString(TEXT("Fix opening coordinates, direction and width before painting the room."));
            return false;
        }
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            if (Layout.FloorCells.Contains(Opening.GetInsideCell(Offset)))
            {
                Relevant.Add(Opening);
                break;
            }
        }
    }
    FDungeonCellSet Floor;
    Floor.Positions = Layout.FloorCells;
    return FDungeonEntityBuilder::CutRoomOpenings(Floor, Relevant, Entity.CellSize, Layout.WallNeighbors, Error);
}

static void DungeonRoomBrushAddFootprint(const TSet<FIntPoint>& Floor, TSet<FIntPoint>& Footprint)
{
    for (const FIntPoint Cell : Floor)
    {
        for (int32 X = -1; X <= 1; ++X)
        {
            for (int32 Y = -1; Y <= 1; ++Y) { Footprint.Add(Cell + FIntPoint(X, Y)); }
        }
    }
}

static bool DungeonRoomBrushCheckGroups(const UDungeonEntity& Entity, const FDungeonRoomBrushLayout& Layout,
    double Height, FName Group, FText& Error)
{
    TSet<FIntPoint> Affected;
    DungeonRoomBrushAddFootprint(Layout.FloorCells, Affected);
    DungeonRoomBrushAddFootprint(Layout.RemovedFloorCells, Affected);
    for (const FDungeonElementPlacement& Placement : Entity.Placements)
    {
        if (!Placement.RoomBrushFloorCell.IsSet() || DungeonRoomBrushOwnsPlacement(Placement, Height, Group)) { continue; }
        const FIntPoint Cell = Placement.RoomBrushFloorCell.GetValue();
        for (int32 X = -1; X <= 1; ++X)
        {
            for (int32 Y = -1; Y <= 1; ++Y)
            {
                if (Affected.Contains(Cell + FIntPoint(X, Y)))
                {
                    Error = FText::FromString(TEXT("Brush groups need separate footprints in the 2D grid. Extend the existing group instead."));
                    return false;
                }
            }
        }
    }
    return true;
}

static bool DungeonRoomBrushAppendWalls(const UDungeonEntity& Entity, const FDungeonRoomBrushLayout& Layout,
    double Height, FName Group, TArray<FDungeonElementPlacement>& Placements, FText& Error)
{
    const int32 First = Placements.Num();
    if (!FDungeonEntityBuilder::BuildRoomWalls(Entity.RoomParts, Layout.WallNeighbors, Entity.CellSize, Placements, Error)) { return false; }
    for (int32 Index = First; Index < Placements.Num(); ++Index)
    {
        FDungeonElementPlacement& Placement = Placements[Index];
        Placement.LocalTransform.SetLocation(Placement.LocalTransform.GetLocation() + FVector(0, 0, Height));
        Placement.GroupName = Group;
        Placement.RoomBrushHeight = Height;
        Placement.RoomBrushFloorCell.Reset();
    }
    return true;
}

bool FRoomBrush::BuildLayout(const UDungeonEntity& Entity, const FIntRect& Cells, double Height,
    FName Group, bool bErase, FDungeonRoomBrushLayout& Layout, FText& Error)
{
    Layout = {};
    Error = FText::GetEmpty();
    if (!Entity.IsManualRoom())
    {
        Error = FText::FromString(TEXT("Room Brush rectangles require a manual room."));
        return false;
    }
    if (Entity.CellSize <= 0 || !FMath::IsFinite(Height))
    {
        Error = FText::FromString(TEXT("Choose a valid cell size and placement height."));
        return false;
    }
    if (Cells.Min.X <= -FDungeonCellSet::MaxCoordinate || Cells.Min.Y <= -FDungeonCellSet::MaxCoordinate
        || Cells.Max.X > FDungeonCellSet::MaxCoordinate || Cells.Max.Y > FDungeonCellSet::MaxCoordinate
        || Cells.Width() <= 0 || Cells.Height() <= 0
        || (!bErase && static_cast<int64>(Cells.Width()) * Cells.Height() > FDungeonEntityBuilder::MaxRoomCells))
    {
        Error = FText::FromString(TEXT("Choose a valid area. Room Brush supports up to 1024 floor cells per group and plane."));
        return false;
    }

    for (const FDungeonElementPlacement& Placement : Entity.Placements)
    {
        if (DungeonRoomBrushOwnsPlacement(Placement, Height, Group) && Placement.RoomBrushFloorCell.IsSet())
        {
            const FIntPoint Cell = Placement.RoomBrushFloorCell.GetValue();
            if (bErase && Cells.Contains(Cell))
            {
                Layout.RemovedFloorCells.Add(Cell);
            }
            else
            {
                Layout.FloorCells.Add(Cell);
            }
        }
    }
    if (!bErase)
    {
        for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
        {
            for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
            {
                const FIntPoint Cell(X, Y);
                if (!Layout.FloorCells.Contains(Cell))
                {
                    Layout.FloorCells.Add(Cell);
                    Layout.AddedFloorCells.Add(Cell);
                }
            }
        }
        if (Layout.FloorCells.Num() > FDungeonEntityBuilder::MaxRoomCells)
        {
            Error = FText::FromString(TEXT("Room Brush supports up to 1024 floor cells per group and plane."));
            return false;
        }
    }

    return DungeonRoomBrushBuildBoundary(Entity, Entity.Openings, Layout, Error);
}

bool FRoomBrush::Apply(UDungeonEntity& Entity, const FIntRect& Cells, double Height, FName Group,
    bool bErase, TArray<int32>& AddedPlacementIndices, FText& Error)
{
    FDungeonRoomBrushLayout Layout;
    if (!BuildLayout(Entity, Cells, Height, Group, bErase, Layout, Error)) { return false; }
    if (bErase && Layout.RemovedFloorCells.IsEmpty()) { return false; }
    if (!DungeonRoomBrushCheckGroups(Entity, Layout, Height, Group, Error)) { return false; }
    TArray<FDungeonElementPlacement> Pending;
    if (!Layout.FloorCells.IsEmpty())
    {
        if (!FDungeonEntityBuilder::ValidateRoomParts(Entity.RoomParts, Entity.CellSize, Error)) { return false; }
        for (const FIntPoint Cell : Layout.AddedFloorCells)
        {
            FDungeonElementPlacement& Placement = Pending.Add_GetRef(
                Entity.RoomParts.MakeFloorPlacement(Cell, Entity.CellSize, Height, FDungeonSeed::Default));
            Placement.GroupName = Group;
            Placement.RoomBrushHeight = Height;
            Placement.RoomBrushFloorCell = Cell;
        }
        if (!DungeonRoomBrushAppendWalls(Entity, Layout, Height, Group, Pending, Error)) { return false; }
    }
    TArray<FDungeonElementPlacement> Placements = Entity.Placements;
    Placements.RemoveAll([Height, Group, &Layout](const FDungeonElementPlacement& Placement)
    {
        if (!DungeonRoomBrushOwnsPlacement(Placement, Height, Group)) { return false; }
        return !Placement.RoomBrushFloorCell.IsSet() || Layout.RemovedFloorCells.Contains(Placement.RoomBrushFloorCell.GetValue());
    });
    const int32 FirstAdded = Placements.Num();
    Placements.Append(MoveTemp(Pending));
    auto Edits = Entity.CellOverrides;
    for (auto It = Edits.CreateIterator(); It; ++It)
    {
        if (Cells.Contains(It.Key()) && (bErase ? Layout.RemovedFloorCells.Contains(It.Key()) : Layout.FloorCells.Contains(It.Key())))
        {
            It.RemoveCurrent();
        }
    }
    FDungeonEntityGrid::RepaintChangedPlacements(Entity.Placements, Placements, Entity.CellSize, Edits);
    FDungeonEntityGrid Grid;
    if (!FDungeonEntityGrid::FromPlacements(Placements, Entity.CellSize, {}, Grid, Error)
        || !Grid.ApplyOverrides(Edits, Error)
        || !FDungeonEntityBuilder::ValidateOpenings(Grid.WalkCells, Entity.Openings, Error)) { return false; }
    const FScopedTransaction Transaction(FText::FromString(bErase ? TEXT("Erase Room Floor") : TEXT("Extend Room")));
    Entity.Modify();
    Entity.CellOverrides = MoveTemp(Edits);
    Entity.Placements = MoveTemp(Placements);
    AddedPlacementIndices.Reset();
    for (int32 Index = FirstAdded; Index < Entity.Placements.Num(); ++Index) { AddedPlacementIndices.Add(Index); }
    FEntityEdit::NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements));
    return true;
}
