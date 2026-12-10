#include "Entity/DungeonEntityGrid.h"
#include "Element/DungeonElementPlacement.h"

FIntPoint FDungeonGridTransform::Rotate(FIntPoint Value, int32 Turns)
{
    switch (Turns & 3)
    {
    case 0: return Value;
    case 1: return FIntPoint(-Value.Y, Value.X);
    case 2: return FIntPoint(-Value.X, -Value.Y);
    default: return FIntPoint(Value.Y, -Value.X);
    }
}

FIntPoint FDungeonGridTransform::TransformCell(FIntPoint Cell) const
{
    // Cell indices name top-left corners. Rotate their centers to preserve the occupied square.
    const FIntPoint Center = TransformPointTwice(Cell * 2 + FIntPoint(1, -1));
    return FIntPoint((Center.X - 1) / 2, (Center.Y + 1) / 2);
}

FDungeonGridTransform FDungeonGridTransform::Inverse() const
{
    const int32 Turns = (4 - QuarterTurns) & 3;
    return {Rotate(Origin * -1, Turns), Turns};
}

FTransform FDungeonGridTransform::ToWorldTransform(int32 CellSize) const
{
    return FTransform(FRotator(0, QuarterTurns * 90.0, 0),
        FVector(static_cast<double>(Origin.X) * CellSize, static_cast<double>(Origin.Y) * CellSize, 0));
}

bool FDungeonCellSet::AddBoxXY(const FBox& Bounds, int32 CellSize)
{
    return AddBoxXY(Bounds, FTransform::Identity, CellSize);
}

bool FDungeonCellSet::AddBoxXY(const FBox& LocalBounds, const FTransform& Transform, int32 CellSize)
{
    if (!LocalBounds.IsValid || LocalBounds.Min.ContainsNaN() || LocalBounds.Max.ContainsNaN() || !Transform.IsValid()) { return false; }
    const FBox Bounds = LocalBounds.TransformBy(Transform);
    if (Bounds.Min.ContainsNaN() || Bounds.Max.ContainsNaN()) { return false; }
    const double Size = FMath::Max(1, CellSize);
    const double Epsilon = Size * 1.e-6;
    if (Bounds.GetSize().X <= Epsilon || Bounds.GetSize().Y <= Epsilon) { return true; }
    FIntPoint Min, Max;
    for (int32 Axis = 0; Axis < 2; ++Axis)
    {
        // Touching a cell edge is not an overlap with its neighbor.
        const double Lower = Bounds.Min[Axis] / Size + 1.e-6;
        const double Upper = Bounds.Max[Axis] / Size - 1.e-6;
        // Y increases toward the left in the top view, so a cell extends toward negative Y.
        const int32 IndexOffset = Axis == 1 ? 1 : 0;
        if (Lower < -MaxCoordinate - IndexOffset || Upper > MaxCoordinate + 1 - IndexOffset) { return false; }
        Min[Axis] = FMath::FloorToInt(Lower) + IndexOffset;
        Max[Axis] = FMath::Max(Min[Axis], FMath::CeilToInt(Upper) - 1 + IndexOffset);
    }
    if (static_cast<int64>(Max.X - Min.X + 1) * (Max.Y - Min.Y + 1) > MaxCells) { return false; }
    // A tilted box projects to a convex polygon. Exclude the empty corners of its XY bounds.
    const FVector Extent = LocalBounds.GetExtent();
    const FVector2D HalfEdges[] = {FVector2D(Transform.TransformVector(FVector(Extent.X, 0, 0))),
        FVector2D(Transform.TransformVector(FVector(0, Extent.Y, 0))), FVector2D(Transform.TransformVector(FVector(0, 0, Extent.Z)))};
    const FVector2D Center(Bounds.GetCenter());
    TArray<TPair<FVector2D, double>, TInlineAllocator<3>> Axes;
    for (const FVector2D Edge : HalfEdges)
    {
        if (FMath::Abs(Edge.X) <= Epsilon || FMath::Abs(Edge.Y) <= Epsilon) { continue; }
        const FVector2D Axis = FVector2D(-Edge.Y, Edge.X).GetSafeNormal();
        double Radius = 0.5 * Size * (FMath::Abs(Axis.X) + FMath::Abs(Axis.Y));
        for (const FVector2D HalfEdge : HalfEdges) { Radius += FMath::Abs(FVector2D::DotProduct(Axis, HalfEdge)); }
        Axes.Emplace(Axis, Radius - Epsilon);
    }
    for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
    {
        for (int32 X = Min.X; X <= Max.X; ++X)
        {
            const FIntPoint Position(X, Y);
            const FVector2D Delta((X + 0.5) * Size - Center.X, (Y - 0.5) * Size - Center.Y);
            if (Axes.ContainsByPredicate([&Delta](const auto& Axis)
                { return FMath::Abs(FVector2D::DotProduct(Delta, Axis.Key)) >= Axis.Value; })) { continue; }
            if (Positions.Num() >= MaxCells && !Positions.Contains(Position)) { return false; }
            Positions.Add(Position);
        }
    }
    return true;
}

FIntRect FDungeonCellSet::GetBounds() const
{
    if (Positions.IsEmpty()) { return FIntRect(0, 0, 0, 0); }
    FIntPoint Min(MAX_int32, MAX_int32), Max(MIN_int32, MIN_int32);
    for (const FIntPoint& Position : Positions)
    {
        Min.X = FMath::Min(Min.X, Position.X);
        Min.Y = FMath::Min(Min.Y, Position.Y);
        Max.X = FMath::Max(Max.X, Position.X);
        Max.Y = FMath::Max(Max.Y, Position.Y);
    }
    return FIntRect(Min, Max + FIntPoint(1, 1));
}

bool FDungeonCellSet::IsConnected() const
{
    if (Positions.IsEmpty()) { return false; }
    const FIntPoint Neighbors[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    TArray<FIntPoint> Queue{*Positions.CreateConstIterator()};
    TSet<FIntPoint> Visited;
    Visited.Add(Queue[0]);
    for (int32 Index = 0; Index < Queue.Num(); ++Index)
    {
        for (const FIntPoint Offset : Neighbors)
        {
            const FIntPoint Next = Queue[Index] + Offset;
            if (Positions.Contains(Next) && !Visited.Contains(Next))
            {
                Visited.Add(Next);
                Queue.Add(Next);
            }
        }
    }
    return Visited.Num() == Positions.Num();
}

bool FDungeonCellSet::operator==(const FDungeonCellSet& Other) const
{
    if (Positions.Num() != Other.Positions.Num()) { return false; }
    for (const FIntPoint& Position : Positions)
    {
        if (!Other.Positions.Contains(Position)) { return false; }
    }
    return true;
}

bool FDungeonEntityGrid::IsOccupied(FIntPoint Cell) const
{
    return WalkCells.Positions.Contains(Cell) || BorderCells.Positions.Contains(Cell) || PlacementCells.Positions.Contains(Cell);
}

EDungeonGridLayer FDungeonEntityGrid::GetLayer(FIntPoint Cell) const
{
    if (WalkCells.Positions.Contains(Cell)) { return EDungeonGridLayer::Walk; }
    if (BorderCells.Positions.Contains(Cell)) { return EDungeonGridLayer::Border; }
    if (PlacementCells.Positions.Contains(Cell)) { return EDungeonGridLayer::Placement; }
    return EDungeonGridLayer::Empty;
}

const FDungeonCellSet* FDungeonEntityGrid::GetCells(EDungeonGridLayer Layer) const
{
    switch (Layer)
    {
    case EDungeonGridLayer::Walk: return &WalkCells;
    case EDungeonGridLayer::Border: return &BorderCells;
    case EDungeonGridLayer::Placement: return &PlacementCells;
    default: return nullptr;
    }
}

void FDungeonEntityGrid::SetLayer(FIntPoint Cell, EDungeonGridLayer Layer)
{
    WalkCells.Positions.Remove(Cell);
    BorderCells.Positions.Remove(Cell);
    PlacementCells.Positions.Remove(Cell);
    switch (Layer)
    {
    case EDungeonGridLayer::Walk: WalkCells.Positions.Add(Cell); break;
    case EDungeonGridLayer::Border: BorderCells.Positions.Add(Cell); break;
    case EDungeonGridLayer::Placement: PlacementCells.Positions.Add(Cell); break;
    case EDungeonGridLayer::Empty: break;
    }
}

bool FDungeonEntityGrid::FromPlacements(const TArray<FDungeonElementPlacement>& Placements, int32 CellSize,
    const FDungeonCellSet& FixedWalk, FDungeonEntityGrid& Result, FText& Error)
{
    Error = FText::GetEmpty();
    if (CellSize < 1 || CellSize > 10000)
    {
        Error = FText::FromString(TEXT("Cell Size must be between 1 and 10000 cm."));
        return false;
    }
    FDungeonEntityGrid Grid;
    FDungeonCellSet FloorEdgeWalls;
    TMap<const UDungeonElement*, TArray<FBox>> ElementBoxes;
    for (int32 Index = 0; Index < Placements.Num(); ++Index)
    {
        const auto& Placement = Placements[Index];
        const UDungeonElement* Element = Placement.Element.Get();
        const FGameplayTag Type = Placement.GetTypeTag();
        const bool bFloor = Type.MatchesTag(DungeonCraftTag_ElementFloor);
        if (!::IsValid(Element) || !FDungeonCraftTags::IsElementType(Type) || !Placement.LocalTransform.IsValid())
        {
            Error = FText::Format(FText::FromString(TEXT("Placement {0} needs a valid element, tag and transform.")), FText::AsNumber(Index + 1));
            return false;
        }
        if (bFloor && !FixedWalk.Positions.IsEmpty()) { continue; }
        const TArray<FBox>* Boxes = ElementBoxes.Find(Element);
        if (!Boxes)
        {
            TArray<FBox>& Loaded = ElementBoxes.Add(Element);
            if (!Element->GetGridBoxes(Loaded))
            {
                Error = FText::Format(FText::FromString(TEXT("Could not load grid geometry for {0}.")), FText::FromString(Element->GetPathName()));
                return false;
            }
            Boxes = &Loaded;
        }
        FDungeonCellSet* Layer = &Grid.PlacementCells;
        if (bFloor) { Layer = &Grid.WalkCells; }
        else if (Type.MatchesTag(DungeonCraftTag_ElementWall))
        {
            Layer = Element->WallPlacement == EDungeonWallPlacement::FloorEdge ? &FloorEdgeWalls : &Grid.BorderCells;
        }
        for (const FBox& Box : *Boxes)
        {
            if (!Layer->AddBoxXY(Box, Placement.LocalTransform, CellSize))
            {
                Error = FText::Format(FText::FromString(TEXT("Placement {0} ({1}) exceeds grid limits or has invalid bounds.")),
                    FText::AsNumber(Index + 1), FText::FromString(Element->GetPathName()));
                return false;
            }
        }
    }
    // A rail shares its supporting tile. A manually displaced rail still occupies any unsupported cells.
    for (const FIntPoint Cell : FloorEdgeWalls.Positions)
    {
        if (!Grid.WalkCells.Positions.Contains(Cell) && !FixedWalk.Positions.Contains(Cell)) { Grid.BorderCells.Positions.Add(Cell); }
    }
    for (const FIntPoint Cell : Grid.BorderCells.Positions)
    {
        Grid.PlacementCells.Positions.Remove(Cell);
        Grid.WalkCells.Positions.Remove(Cell);
    }
    for (const FIntPoint Cell : Grid.PlacementCells.Positions) { Grid.WalkCells.Positions.Remove(Cell); }
    for (const FIntPoint Cell : FixedWalk.Positions) { Grid.SetLayer(Cell, EDungeonGridLayer::Walk); }
    Result = MoveTemp(Grid);
    return true;
}

#if WITH_EDITOR
void FDungeonEntityGrid::RepaintPlacementCells(const FDungeonElementPlacement& Placement, int32 CellSize,
    TMap<FIntPoint, EDungeonGridLayer>& Edits)
{
    if (Edits.IsEmpty() || !::IsValid(Placement.Element.Get())) { return; }
    TArray<FBox> Boxes;
    Placement.Element->GetGridBoxes(Boxes);
    for (const FBox& Box : Boxes)
    {
        FDungeonCellSet Cells;
        Cells.AddBoxXY(Box, Placement.LocalTransform, CellSize);
        for (FIntPoint Cell : Cells.Positions) { Edits.Remove(Cell); }
    }
}

void FDungeonEntityGrid::RepaintChangedPlacements(TConstArrayView<FDungeonElementPlacement> Before,
    TConstArrayView<FDungeonElementPlacement> After, int32 CellSize, TMap<FIntPoint, EDungeonGridLayer>& Edits)
{
    if (Edits.IsEmpty()) { return; }
    // A rectangle rebuild can reorder identical wall modules. Only unmatched geometry affects cells.
    const auto Key = [](const FDungeonElementPlacement& P)
    {
        return HashCombineFast(GetTypeHash(P.Element.Get()), GetTypeHash(P.LocalTransform));
    };
    TMap<uint32, TArray<const FDungeonElementPlacement*>> Previous;
    for (const auto& P : Before) { Previous.FindOrAdd(Key(P)).Add(&P); }
    for (const auto& P : After)
    {
        if (auto* Matches = Previous.Find(Key(P)))
        {
            const int32 Index = Matches->IndexOfByPredicate([&P](const auto* Old)
            {
                return Old->Element == P.Element && Old->GetTypeTag() == P.GetTypeTag()
                    && Old->LocalTransform.Equals(P.LocalTransform, 0.0);
            });
            if (Index != INDEX_NONE) { Matches->RemoveAtSwap(Index); continue; }
        }
        RepaintPlacementCells(P, CellSize, Edits);
    }
    for (const auto& Pair : Previous)
    {
        for (const auto* Removed : Pair.Value) { RepaintPlacementCells(*Removed, CellSize, Edits); }
    }
}
#endif

bool FDungeonEntityGrid::ApplyOverrides(const TMap<FIntPoint, EDungeonGridLayer>& Overrides, FText& Error, bool bFixedPassage)
{
    for (const auto& Pair : Overrides)
    {
        if (bFixedPassage && (Pair.Value == EDungeonGridLayer::Walk || WalkCells.Positions.Contains(Pair.Key)))
        {
            Error = FText::FromString(TEXT("Corridor cell overrides must be outside the fixed walk area."));
            return false;
        }
        if (!FDungeonCellSet::IsInBounds(Pair.Key) || Pair.Value > EDungeonGridLayer::Empty)
        {
            Error = FText::FromString(TEXT("A cell override has an invalid coordinate or type."));
            return false;
        }
        SetLayer(Pair.Key, Pair.Value);
    }
    if (!IsValid())
    {
        Error = FText::FromString(TEXT("The edited grid exceeds the logical cell limits."));
        return false;
    }
    return true;
}

FDungeonCellSet FDungeonEntityGrid::GetOccupiedCells() const
{
    FDungeonCellSet Result = WalkCells;
    Result.Positions.Append(BorderCells.Positions);
    Result.Positions.Append(PlacementCells.Positions);
    return Result;
}

bool FDungeonEntityGrid::IsValid() const
{
    for (const FDungeonCellSet* Set : {&WalkCells, &BorderCells, &PlacementCells})
    {
        if (Set->Positions.Num() > FDungeonCellSet::MaxCells) { return false; }
        for (const FIntPoint Position : Set->Positions)
        {
            if (!FDungeonCellSet::IsInBounds(Position)) { return false; }
        }
    }
    for (const FIntPoint& Position : WalkCells.Positions)
    {
        if (BorderCells.Positions.Contains(Position) || PlacementCells.Positions.Contains(Position)) { return false; }
    }
    for (const FIntPoint& Position : BorderCells.Positions)
    {
        if (PlacementCells.Positions.Contains(Position)) { return false; }
    }
    return true;
}
