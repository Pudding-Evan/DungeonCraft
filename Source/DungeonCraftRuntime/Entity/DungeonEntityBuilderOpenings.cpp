#include "Entity/DungeonEntityBuilder.h"

#include "Math/RandomStream.h"

static const FIntPoint DungeonOpeningDirections[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

bool FDungeonEntityBuilder::SealRoomOpenings(const FDungeonRoomParts& Parts, TConstArrayView<int32> OpeningIndices,
    FDungeonEntityInstanceData& Room, FText& Error)
{
    Error = FText::GetEmpty();
    if (OpeningIndices.IsEmpty()) { return true; }
    if (!ValidateRoomCellSize(Room.CellSize, Error)) { return false; }
    TMap<FIntPoint, uint8> Walls;
    for (const int32 Index : OpeningIndices)
    {
        if (!Room.Openings.IsValidIndex(Index))
        {
            Error = FText::FromString(TEXT("The closing wall refers to an invalid room opening."));
            return false;
        }
        const FDungeonEntityOpening& Opening = Room.Openings[Index];
        const int32 Face = MakeArrayView(DungeonOpeningDirections).IndexOfByKey(Opening.Outward);
        if (Face == INDEX_NONE)
        {
            Error = FText::FromString(TEXT("A closing wall needs a cardinal opening direction."));
            return false;
        }
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            const FIntPoint Cell = Opening.GetOutsideCell(Offset);
            if (Room.Grid.IsOccupied(Cell) || Walls.Contains(Cell))
            {
                Error = FText::Format(FText::FromString(TEXT("Opening {0} needs empty outside cells for its closing wall.")),
                    FText::AsNumber(Index + 1));
                return false;
            }
            Walls.Add(Cell, static_cast<uint8>(1u << Face));
        }
    }
    return BuildWalls(Parts, Walls, Room.CellSize, true, Room.Placements, Error, &Room.Grid.BorderCells);
}

bool FDungeonEntityBuilder::ValidateOpenings(const FDungeonCellSet& WalkCells,
    const TArray<FDungeonEntityOpening>& Openings, FText& Error)
{
    Error = FText::GetEmpty();
    TSet<FIntPoint> Edges;
    for (int32 Index = 0; Index < Openings.Num(); ++Index)
    {
        const FDungeonEntityOpening& Opening = Openings[Index];
        if (!Opening.IsValid())
        {
            Error = FText::Format(FText::FromString(TEXT("Opening {0} needs valid grid coordinates, direction, width, Tag and Allowed Tags.")),
                FText::AsNumber(Index + 1));
            return false;
        }
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            const FIntPoint Inside = Opening.GetInsideCell(Offset);
            const FIntPoint Outside = Inside + Opening.Outward;
            const FIntPoint Edge = FDungeonEntityGrid::EdgeCenterTwice(Inside, Outside);
            if (!WalkCells.Positions.Contains(Inside) || WalkCells.Positions.Contains(Outside) || Edges.Contains(Edge)
                || !FDungeonCellSet::IsInBounds(Outside))
            {
                Error = FText::Format(FText::FromString(TEXT("Opening {0} must follow an unused edge of the walk cells within the grid limits.")),
                    FText::AsNumber(Index + 1));
                return false;
            }
            Edges.Add(Edge);
        }
    }
    return true;
}

bool FDungeonEntityBuilder::CutRoomOpenings(const FDungeonCellSet& Floor, const TArray<FDungeonEntityOpening>& Openings,
    int32 CellSize, TMap<FIntPoint, uint8>& Walls, FText& Error)
{
    if (!ValidateRoomCellSize(CellSize, Error)) { return false; }
    if (!ValidateOpenings(Floor, Openings, Error)) { return false; }
    TSet<FIntPoint> Removed;
    for (int32 Index = 0; Index < Openings.Num(); ++Index)
    {
        const FDungeonEntityOpening& Opening = Openings[Index];
        if (Opening.WidthInCells % (100 / CellSize) != 0)
        {
            Error = FText::Format(FText::FromString(TEXT("Opening {0} must follow the floor edge and span complete 1m modules.")),
                FText::AsNumber(Index + 1));
            return false;
        }
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            const FIntPoint Cell = Opening.GetOutsideCell(Offset);
            const uint8* Mask = Walls.Find(Cell);
            const uint32 Edges = Mask ? *Mask & 0x0F : 0;
            if (!FMath::IsPowerOfTwo(Edges) || DungeonOpeningDirections[FMath::CountTrailingZeros(Edges)] != Opening.Outward
                || Removed.Contains(Cell))
            {
                Error = FText::Format(FText::FromString(TEXT("Opening {0} needs an unused straight wall. Corners and shared walls cannot be cut.")),
                    FText::AsNumber(Index + 1));
                return false;
            }
            Removed.Add(Cell);
        }
    }
    for (const FIntPoint Cell : Removed) { Walls.Remove(Cell); }
    return true;
}

bool FDungeonEntityBuilder::GenerateRoomOpenings(const FDungeonRoomGeneration& Settings, const FDungeonOpeningRules& Rules,
    int32 CellSize, FRandomStream& Random,
    const TMap<FIntPoint, uint8>& Walls, TArray<FDungeonEntityOpening>& Openings, FText& Error)
{
    if (Settings.MinOpenings < 0 || Settings.MaxOpenings < Settings.MinOpenings || Settings.MaxOpenings > 64)
    {
        Error = FText::FromString(TEXT("Set an opening count range between 0 and 64."));
        return false;
    }
    if (Settings.MaxOpenings == 0) { Openings.Reset(); return true; }
    const int32 Module = 100 / CellSize;
    const int32 Width = Settings.OpeningWidthInCells;
    if (Width < 1 || Width > 64 || Width % Module != 0 || !Rules.IsValid())
    {
        Error = FText::FromString(TEXT("Opening width must be 1-64 cells in complete 1m modules. Configure Opening Rules with a Tag and Allowed Tags."));
        return false;
    }

    TArray<FIntPoint> Cells;
    Walls.GetKeys(Cells);
    Cells.Sort([](FIntPoint A, FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
    TSet<FIntPoint> Visited;
    TArray<FDungeonEntityOpening> Candidates;
    for (const FIntPoint Start : Cells)
    {
        const uint32 Edges = Walls.FindChecked(Start) & 0x0F;
        if (!FMath::IsPowerOfTwo(Edges) || Visited.Contains(Start)) { continue; }
        const uint32 Face = FMath::CountTrailingZeros(Edges);
        const FIntPoint Step = Face % 2 == 0 ? FIntPoint(1, 0) : FIntPoint(0, 1);
        int32 Length = 0;
        while (const uint8* Next = Walls.Find(Start + Step * Length))
        {
            if ((*Next & 0x0F) != Edges) { break; }
            Visited.Add(Start + Step * Length);
            ++Length;
        }
        if (Length % Module != 0 || Length < Width + 2 * Module) { continue; }

        // Reserve intact 1m pieces at both ends and between candidate openings.
        const int32 Capacity = (Length - Module) / (Width + Module);
        const int32 Slack = Length - Capacity * Width - (Capacity + 1) * Module;
        const int32 Offset = Module + Random.RandRange(0, Slack / Module) * Module;
        for (int32 Index = 0; Index < Capacity; ++Index)
        {
            const FIntPoint Outward = DungeonOpeningDirections[Face];
            Candidates.Add(Rules.MakeOpening(Start + Step * (Offset + Index * (Width + Module)) - Outward, Outward, Width));
        }
    }
    if (Candidates.Num() < Settings.MaxOpenings)
    {
        Error = FText::Format(FText::FromString(TEXT("This room fits {0} openings with 1m wall spacing, below Max Openings ({1}). Increase room size or reduce width/count.")),
            FText::AsNumber(Candidates.Num()), FText::AsNumber(Settings.MaxOpenings));
        return false;
    }
    for (int32 Index = 0; Index < Candidates.Num(); ++Index)
    {
        Candidates.Swap(Index, Random.RandRange(Index, Candidates.Num() - 1));
    }
    const int32 Count = Random.RandRange(Settings.MinOpenings, Settings.MaxOpenings);
    TArray<FDungeonEntityOpening> Pending;
    TSet<FIntPoint> UsedDirections;
    TSet<int32> Selected;
    for (int32 Pass = 0; Pass < 2 && Pending.Num() < Count; ++Pass)
    {
        for (int32 Index = 0; Index < Candidates.Num() && Pending.Num() < Count; ++Index)
        {
            const FDungeonEntityOpening& Candidate = Candidates[Index];
            if (Selected.Contains(Index) || (Pass == 0 && UsedDirections.Contains(Candidate.Outward))) { continue; }
            Pending.Add(Candidate);
            UsedDirections.Add(Candidate.Outward);
            Selected.Add(Index);
        }
    }
    Openings = MoveTemp(Pending);
    return true;
}
