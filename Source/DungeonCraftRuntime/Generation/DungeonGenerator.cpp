#include "Generation/DungeonGenerator.h"

#include "Algo/AllOf.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Entity/DungeonEntityOpeningMatcher.h"
#include "Generation/DungeonDefinition.h"
#include "Generation/DungeonSeed.h"
#include "Math/RandomStream.h"

static FVector2D DungeonLayoutCenter(const FDungeonLayoutInstance& Instance)
{
    const FIntRect Bounds = Instance.Data.Grid.WalkCells.GetBounds();
    return FVector2D(Instance.GridTransform.TransformPointTwice(Bounds.Min + Bounds.Max + FIntPoint(0, -2))) * 0.5;
}

static bool DungeonLayoutCanMatch(const FDungeonLayoutInstance& A, int32 OpeningA,
    const FDungeonLayoutInstance& B, int32 OpeningB)
{
    FText Error;
    return FDungeonEntityOpeningMatcher::CanMatch(A.Data, OpeningA, B.Data, OpeningB, Error);
}

struct FDungeonSolverRoom
{
    int32 Instance{INDEX_NONE};
    int32 Entry{0};
};

struct FRoomOpeningRef
{
    int32 RoomIndex{INDEX_NONE};
    int32 OpeningIndex{INDEX_NONE};
};

struct FDungeonGrowthTarget
{
    // Prepared room templates outlive every growth candidate.
    const FDungeonLayoutInstance* Room;
    int32 OpeningIndex;
};

struct FGrowthOpening
{
    FRoomOpeningRef Source;
    TArray<int32> RangeIndices;
};

struct FDoorChoice
{
    int32 TemplateIndex{INDEX_NONE};
    int32 RoomSide{0};
};

struct FDungeonSolverPart
{
    FDungeonLayoutInstance Instance;
    int32 Entry{0};
    int32 Exit{1};
};

struct FDungeonSolverProposal
{
    FRoomOpeningRef Source;
    FRoomOpeningRef Target;
    TArray<FDungeonSolverPart> Parts;
    TSet<FIntPoint> Occupied;
    TMap<FIntPoint, int32> Walk;
    TSet<FIntPoint> Reserved;
    TSet<FIntPoint> Seams;
    double Score{TNumericLimits<double>::Max()};
};

struct FDungeonWingPair
{
    FRoomOpeningRef Left;
    FRoomOpeningRef Right;
    int32 RangeIndex;
};

struct FCorridorTemplateRange
{
    int32 First;
    int32 Count;
};

class FDungeonLayoutSolver
{
public:
    FDungeonLayoutSolver(const UDungeonDefinition& InDefinition, int32 Seed, int32 Retry, int32 InRoomCount, int32 InManualCount);
    bool Run(const TMap<const UDungeonEntity*, FDungeonEntityInstanceData>& FixedTemplates,
        FDungeonLayout& Result, FText& Error);

private:
    bool Prepare(const TMap<const UDungeonEntity*, FDungeonEntityInstanceData>& FixedTemplates, FText& Error);
    bool BuildTemplate(UDungeonEntity* Entity, int32 Seed, const FDungeonCorridorParameters& Parameters,
        FDungeonLayoutInstance& Result, FText& Error) const;
    TArray<FRoomOpeningRef> FindFreeOpenings() const;
    TArray<TArray<FDungeonGrowthTarget>> FindGrowthTargets(const TArray<FDungeonLayoutInstance>& Templates) const;
    TArray<FGrowthOpening> FindGrowthOpenings(const TArray<FRoomOpeningRef>& FreeOpenings,
        const TArray<TArray<FDungeonGrowthTarget>>& TargetsByRange) const;
    TArray<FDungeonWingPair> FindWingPairs(const TArray<TArray<FDungeonGrowthTarget>>& LeftTargets,
        const TArray<TArray<FDungeonGrowthTarget>>& RightTargets) const;
    bool GrowWings(bool bFirstManual, bool bSecondManual);
    bool CanPlaceTogether(const FDungeonSolverProposal& Left, const FDungeonSolverProposal& Right) const;
    TArray<FDoorChoice> FindDoorChoices(const FDungeonLayoutInstance& Room, int32 Opening,
        const FDungeonLayoutInstance& Corridor, int32 CorridorOpening) const;
    bool CanConnect(const FDungeonLayoutInstance& Room, int32 Opening,
        const FDungeonLayoutInstance& Corridor, int32 CorridorOpening) const;
    bool ChooseDoor(const FDungeonLayoutInstance& Room, int32 Opening, const FDungeonLayoutInstance& Corridor,
        int32 CorridorOpening, FDoorChoice& Choice);
    TSet<FIntPoint> ReleasedCells(FRoomOpeningRef A, FRoomOpeningRef B) const;
    bool Append(FDungeonSolverProposal& Proposal, FDungeonLayoutInstance Instance, int32 Entry, int32 Exit,
        const TSet<FIntPoint>& Released);
    bool AppendPassage(FDungeonSolverProposal& Proposal, const FDungeonLayoutInstance& Corridor,
        FDoorChoice StartDoor, FDoorChoice EndDoor, const TSet<FIntPoint>& Released);
    bool ReserveRoom(FDungeonSolverProposal& Proposal, const FDungeonLayoutInstance& Instance, int32 Entry,
        const TSet<FIntPoint>& Released) const;
    bool CheckSeams(const FDungeonSolverProposal& Proposal) const;
    bool ProposeGrowth(FRoomOpeningRef Source, const FDungeonLayoutInstance& Room, int32 Entry,
        const FDungeonLayoutInstance& Corridor, FDungeonSolverProposal& Proposal);
    bool Grow(bool bManual, bool bAxial);
    void Commit(FDungeonSolverProposal&& Proposal);
    void Release(FRoomOpeningRef OpeningRef);
    void AddLoops();
    bool GetLoopEnd(const FDungeonLayoutInstance& Room, int32 Opening, FDoorChoice Door, FDungeonOpeningFrame& End) const;
    bool TryLoop(FRoomOpeningRef Source, FRoomOpeningRef Target, int32 FirstStraightIndex,
        FDungeonSolverProposal& Proposal);
    bool Finish(FText& Error);

    const UDungeonDefinition& Definition;
    const FDungeonGenerationSettings& Settings;
    FRandomStream Random;
    FDungeonLayout Layout;
    int32 TargetRooms{0};
    int32 TargetManualRooms{0};
    TArray<FDungeonLayoutInstance> ManualTemplates;
    TArray<FDungeonLayoutInstance> ProceduralTemplates;
    TArray<FDungeonLayoutInstance> CorridorTemplates;
    // Each range holds one corridor asset's templates, with straight paths first in length order.
    TArray<FCorridorTemplateRange> CorridorRanges;
    TArray<FDungeonLayoutInstance> DoorTemplates;
    TArray<FDungeonSolverRoom> Rooms;
    TSet<FIntPoint> Occupied;
    TSet<FIntPoint> Walk;
    // Each unused room opening owns its closing-wall cells until it is connected.
    TSet<FIntPoint> Reserved;
};

FDungeonLayoutSolver::FDungeonLayoutSolver(const UDungeonDefinition& InDefinition, int32 Seed, int32 Retry,
    int32 InRoomCount, int32 InManualCount)
    : Definition(InDefinition), Settings(InDefinition.Settings),
      Random(1 + static_cast<int32>((Seed - 1 + Retry * 104729ll) % MAX_int32)),
      TargetRooms(InRoomCount), TargetManualRooms(InManualCount)
{
    Layout.Seed = Seed;
}

bool FDungeonLayoutSolver::BuildTemplate(UDungeonEntity* Entity, int32 Seed, const FDungeonCorridorParameters& Parameters,
    FDungeonLayoutInstance& Result, FText& Error) const
{
    Result.Entity = Entity;
    Result.Seed = Seed;
    Result.bManualRoom = Entity->IsManualRoom();
    if (FDungeonEntityBuilder::Build(*Entity, {Seed, Parameters, true}, Result.Data, Error)) { return true; }
    Error = FText::Format(FText::FromString(TEXT("{0}, seed {1}: {2}")),
        Entity->DisplayName, FText::AsNumber(Seed), Error);
    return false;
}

bool FDungeonLayoutSolver::Prepare(const TMap<const UDungeonEntity*, FDungeonEntityInstanceData>& FixedTemplates, FText& Error)
{
    // Membership is a set in the workbench. Click order must not change how the seed is consumed.
    auto Entities = Definition.Catalog;
    Entities.Sort([](const UDungeonEntity& A, const UDungeonEntity& B)
    {
        return A.GetPathName() < B.GetPathName();
    });
    for (UDungeonEntity* Entity : Entities)
    {
        FDungeonCorridorParameters Parameters;
        FDungeonLayoutInstance Instance;
        if (Entity->GetFamilyTag() == DungeonCraftTag_EntityRoom && !Entity->IsManualRoom())
        {
            const int32 Variants = FMath::Max(6, TargetRooms - TargetManualRooms);
            for (int32 Variant = 0; Variant < Variants; ++Variant)
            {
                const int32 RoomSeed = FMath::Max(1, Random.RandHelper(MAX_int32));
                if (!BuildTemplate(Entity, RoomSeed, Parameters, Instance, Error)) { return false; }
                ProceduralTemplates.Add(MoveTemp(Instance));
            }
            continue;
        }

        Instance.Entity = Entity;
        Instance.bManualRoom = Entity->IsManualRoom();
        Instance.Data = FixedTemplates.FindChecked(Entity);
        if (Instance.bManualRoom) { ManualTemplates.Add(MoveTemp(Instance)); continue; }
        if (Entity->GetFamilyTag() == DungeonCraftTag_EntityDoor) { DoorTemplates.Add(MoveTemp(Instance)); continue; }

        const int32 First = CorridorTemplates.Add(MoveTemp(Instance));
        for (int32 Length = Settings.MinCorridorLength + 1; Length <= Settings.MaxCorridorLength; ++Length)
        {
            Parameters.Segments[0].Length = Length;
            if (!BuildTemplate(Entity, FDungeonSeed::Default, Parameters, Instance, Error)) { return false; }
            CorridorTemplates.Add(MoveTemp(Instance));
        }
        for (int32 Variant = 0; Variant < 24 && Settings.MaxCorridorTurns > 0; ++Variant)
        {
            const int32 Length = Random.RandRange(Settings.MinCorridorLength, Settings.MaxCorridorLength);
            const int32 Turns = Random.RandRange(1, Settings.MaxCorridorTurns);
            if (Length < Turns + 1) { continue; }
            Parameters.Segments.SetNum(Turns + 1);
            for (FDungeonCorridorSegment& Segment : Parameters.Segments) { Segment.Length = 1; }
            for (int32 Cell = Turns + 1; Cell < Length; ++Cell) { ++Parameters.Segments[Random.RandRange(0, Turns)].Length; }
            for (int32 Index = 0; Index <= Turns; ++Index)
            {
                Parameters.Segments[Index].TurnAfter = Index == Turns ? EDungeonCorridorTurn::None
                    : Random.RandRange(0, 1) == 0 ? EDungeonCorridorTurn::Left : EDungeonCorridorTurn::Right;
            }
            // Skip sampled paths that fold over themselves.
            FText PathError;
            if (BuildTemplate(Entity, FDungeonSeed::Default, Parameters, Instance, PathError)) { CorridorTemplates.Add(MoveTemp(Instance)); }
        }
        CorridorRanges.Add({First, CorridorTemplates.Num() - First});
    }
    return true;
}

TArray<FRoomOpeningRef> FDungeonLayoutSolver::FindFreeOpenings() const
{
    TArray<FRoomOpeningRef> Result;
    for (int32 Room = 0; Room < Rooms.Num(); ++Room)
    {
        const FDungeonSolverRoom& State = Rooms[Room];
        const FDungeonLayoutInstance& Instance = Layout.Instances[State.Instance];
        if (Instance.GetConnections().Num() >= Settings.MaxConnectionsPerRoom) { continue; }
        for (int32 Opening = 0; Opening < Instance.Data.Openings.Num(); ++Opening)
        {
            if (!Instance.GetConnections().Contains(Opening)) { Result.Add({Room, Opening}); }
        }
    }
    return Result;
}

TArray<FDungeonWingPair> FDungeonLayoutSolver::FindWingPairs(
    const TArray<TArray<FDungeonGrowthTarget>>& LeftTargets, const TArray<TArray<FDungeonGrowthTarget>>& RightTargets) const
{
    TArray<FDungeonWingPair> Pairs;
    for (int32 RoomIndex = 0; RoomIndex < Rooms.Num(); ++RoomIndex)
    {
        const FDungeonSolverRoom& Room = Rooms[RoomIndex];
        const FDungeonLayoutInstance& Parent = Layout.Instances[Room.Instance];
        if (Parent.GetConnections().Num() + 2 > Settings.MaxConnectionsPerRoom) { continue; }
        const FIntPoint Entrance = Parent.GetOpeningFrame(Room.Entry).Outward;
        const FIntPoint Left(-Entrance.Y, Entrance.X);
        const TArray<int32> FreeOpenings = Parent.GetUnusedOpenings();
        for (int32 A : FreeOpenings)
        {
            if (Parent.GetOpeningFrame(A).Outward != Left) { continue; }
            for (int32 B : FreeOpenings)
            {
                if (Parent.GetOpeningFrame(B).Outward == Left * -1
                    && Parent.Data.Openings[A].WidthInCells == Parent.Data.Openings[B].WidthInCells)
                {
                    for (int32 RangeIndex = 0; RangeIndex < CorridorRanges.Num(); ++RangeIndex)
                    {
                        const auto& Corridor = CorridorTemplates[CorridorRanges[RangeIndex].First];
                        if (!LeftTargets[RangeIndex].IsEmpty() && !RightTargets[RangeIndex].IsEmpty()
                            && CanConnect(Parent, A, Corridor, 0) && CanConnect(Parent, B, Corridor, 0))
                        {
                            Pairs.Add({{RoomIndex, A}, {RoomIndex, B}, RangeIndex});
                        }
                    }
                }
            }
        }
    }
    return Pairs;
}

TArray<FDoorChoice> FDungeonLayoutSolver::FindDoorChoices(const FDungeonLayoutInstance& Room, int32 Opening,
    const FDungeonLayoutInstance& Corridor, int32 CorridorOpening) const
{
    TArray<FDoorChoice> Choices;
    for (int32 Index = 0; Index < DoorTemplates.Num(); ++Index)
    {
        for (int32 Side = 0; Side < 2; ++Side)
        {
            if (DungeonLayoutCanMatch(Room, Opening, DoorTemplates[Index], Side)
                && DungeonLayoutCanMatch(DoorTemplates[Index], 1 - Side, Corridor, CorridorOpening))
            {
                Choices.Add({Index, Side});
            }
        }
    }
    return Choices;
}

bool FDungeonLayoutSolver::CanConnect(const FDungeonLayoutInstance& Room, int32 Opening,
    const FDungeonLayoutInstance& Corridor, int32 CorridorOpening) const
{
    return DungeonLayoutCanMatch(Room, Opening, Corridor, CorridorOpening)
        || !FindDoorChoices(Room, Opening, Corridor, CorridorOpening).IsEmpty();
}

bool FDungeonLayoutSolver::ChooseDoor(const FDungeonLayoutInstance& Room, int32 Opening,
    const FDungeonLayoutInstance& Corridor, int32 CorridorOpening, FDoorChoice& Choice)
{
    Choice = FDoorChoice();
    const bool bDirect = DungeonLayoutCanMatch(Room, Opening, Corridor, CorridorOpening);
    const TArray<FDoorChoice> Choices = FindDoorChoices(Room, Opening, Corridor, CorridorOpening);
    if (Choices.IsEmpty()) { return bDirect; }
    if (!bDirect || Random.FRand() < Settings.DoorChance) { Choice = Choices[Random.RandRange(0, Choices.Num() - 1)]; }
    return true;
}

TSet<FIntPoint> FDungeonLayoutSolver::ReleasedCells(FRoomOpeningRef A, FRoomOpeningRef B) const
{
    TSet<FIntPoint> Result;
    for (FRoomOpeningRef OpeningRef : {A, B})
    {
        if (OpeningRef.RoomIndex == INDEX_NONE) { continue; }
        const FDungeonLayoutInstance& Instance = Layout.Instances[Rooms[OpeningRef.RoomIndex].Instance];
        const FDungeonEntityOpening& Opening = Instance.Data.Openings[OpeningRef.OpeningIndex];
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            Result.Add(Instance.GridTransform.TransformCell(Opening.GetOutsideCell(Offset)));
        }
    }
    return Result;
}

bool FDungeonLayoutSolver::Append(FDungeonSolverProposal& Proposal, FDungeonLayoutInstance Instance, int32 Entry, int32 Exit,
    const TSet<FIntPoint>& Released)
{
    const FDungeonLayoutInstance& From = Proposal.Parts.IsEmpty()
        ? Layout.Instances[Rooms[Proposal.Source.RoomIndex].Instance] : Proposal.Parts.Last().Instance;
    const int32 FromOpening = Proposal.Parts.IsEmpty() ? Proposal.Source.OpeningIndex : Proposal.Parts.Last().Exit;
    if (!DungeonLayoutCanMatch(From, FromOpening, Instance, Entry)
        || !Instance.Data.Openings[Entry].GetFrame().AlignTo(From.GetOpeningFrame(FromOpening), Instance.GridTransform)) { return false; }
    const FDungeonCellSet Cells = Instance.Data.Grid.GetOccupiedCells();
    for (const FIntPoint Cell : Cells.Positions)
    {
        const FIntPoint World = Instance.GridTransform.TransformCell(Cell);
        if (Occupied.Contains(World) || Proposal.Occupied.Contains(World)
            || (Reserved.Contains(World) && !Released.Contains(World))) { return false; }
        Proposal.Occupied.Add(World);
    }
    if (Occupied.Num() + Proposal.Occupied.Num() > FDungeonCellSet::MaxCells) { return false; }
    for (const FIntPoint Cell : Instance.Data.Grid.WalkCells.Positions)
    {
        Proposal.Walk.Add(Instance.GridTransform.TransformCell(Cell), Proposal.Parts.Num());
    }
    From.AddOpeningEdges(FromOpening, Proposal.Seams);
    Proposal.Parts.Add({MoveTemp(Instance), Entry, Exit});
    return true;
}

bool FDungeonLayoutSolver::AppendPassage(FDungeonSolverProposal& Proposal, const FDungeonLayoutInstance& Corridor,
    FDoorChoice StartDoor, FDoorChoice EndDoor, const TSet<FIntPoint>& Released)
{
    if (StartDoor.TemplateIndex != INDEX_NONE
        && !Append(Proposal, DoorTemplates[StartDoor.TemplateIndex], StartDoor.RoomSide, 1 - StartDoor.RoomSide, Released)) { return false; }
    if (!Append(Proposal, Corridor, 0, 1, Released)) { return false; }
    return EndDoor.TemplateIndex == INDEX_NONE
        || Append(Proposal, DoorTemplates[EndDoor.TemplateIndex], 1 - EndDoor.RoomSide, EndDoor.RoomSide, Released);
}

bool FDungeonLayoutSolver::ReserveRoom(FDungeonSolverProposal& Proposal, const FDungeonLayoutInstance& Instance,
    int32 Entry, const TSet<FIntPoint>& Released) const
{
    for (int32 Index = 0; Index < Instance.Data.Openings.Num(); ++Index)
    {
        if (Index == Entry) { continue; }
        const FDungeonEntityOpening& Opening = Instance.Data.Openings[Index];
        for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
        {
            const FIntPoint Cell = Instance.GridTransform.TransformCell(Opening.GetOutsideCell(Offset));
            if (Occupied.Contains(Cell) || Proposal.Occupied.Contains(Cell) || Proposal.Reserved.Contains(Cell)
                || (Reserved.Contains(Cell) && !Released.Contains(Cell))) { return false; }
            Proposal.Reserved.Add(Cell);
        }
    }
    return true;
}

bool FDungeonLayoutSolver::CheckSeams(const FDungeonSolverProposal& Proposal) const
{
    const FIntPoint Directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto& Pair : Proposal.Walk)
    {
        for (const FIntPoint Direction : Directions)
        {
            const FIntPoint Next = Pair.Key + Direction;
            const int32* Pending = Proposal.Walk.Find(Next);
            if ((Walk.Contains(Next) || (Pending && *Pending != Pair.Value))
                && !Proposal.Seams.Contains(FDungeonEntityGrid::EdgeCenterTwice(Pair.Key, Next))) { return false; }
        }
    }
    return true;
}

bool FDungeonLayoutSolver::ProposeGrowth(FRoomOpeningRef Source, const FDungeonLayoutInstance& Room, int32 Entry,
    const FDungeonLayoutInstance& Corridor, FDungeonSolverProposal& Proposal)
{
    Proposal.Source = Source;
    const FDungeonLayoutInstance& Parent = Layout.Instances[Rooms[Source.RoomIndex].Instance];
    FDoorChoice StartDoor, EndDoor;
    if (!ChooseDoor(Parent, Source.OpeningIndex, Corridor, 0, StartDoor)
        || !ChooseDoor(Room, Entry, Corridor, 1, EndDoor)) { return false; }
    const TSet<FIntPoint> Released = ReleasedCells(Source, {});
    if (!AppendPassage(Proposal, Corridor, StartDoor, EndDoor, Released)) { return false; }
    FDungeonLayoutInstance Child = Room;
    Child.Depth = Parent.Depth + 1;
    if (!Append(Proposal, MoveTemp(Child), Entry, INDEX_NONE, Released)) { return false; }
    if (!ReserveRoom(Proposal, Proposal.Parts.Last().Instance, Entry, Released)) { return false; }
    return CheckSeams(Proposal);
}

TArray<TArray<FDungeonGrowthTarget>> FDungeonLayoutSolver::FindGrowthTargets(const TArray<FDungeonLayoutInstance>& Templates) const
{
    TArray<TArray<FDungeonGrowthTarget>> TargetsByRange;
    TargetsByRange.SetNum(CorridorRanges.Num());
    for (const FDungeonLayoutInstance& Room : Templates)
    {
        const bool bUsed = Layout.Instances.ContainsByPredicate([&Room](const FDungeonLayoutInstance& Placed)
            { return Placed.Entity == Room.Entity && (Room.bManualRoom || Placed.Seed == Room.Seed); });
        if (bUsed) { continue; }
        for (int32 RangeIndex = 0; RangeIndex < CorridorRanges.Num(); ++RangeIndex)
        {
            for (int32 Opening = 0; Opening < Room.Data.Openings.Num(); ++Opening)
            {
                if (CanConnect(Room, Opening, CorridorTemplates[CorridorRanges[RangeIndex].First], 1))
                {
                    TargetsByRange[RangeIndex].Add({&Room, Opening});
                }
            }
        }
    }
    return TargetsByRange;
}

TArray<FGrowthOpening> FDungeonLayoutSolver::FindGrowthOpenings(const TArray<FRoomOpeningRef>& FreeOpenings,
    const TArray<TArray<FDungeonGrowthTarget>>& TargetsByRange) const
{
    TArray<FGrowthOpening> Frontier;
    for (const FRoomOpeningRef OpeningRef : FreeOpenings)
    {
        const FDungeonLayoutInstance& Room = Layout.Instances[Rooms[OpeningRef.RoomIndex].Instance];
        TArray<int32> RangeIndices;
        for (int32 RangeIndex = 0; RangeIndex < CorridorRanges.Num(); ++RangeIndex)
        {
            if (!TargetsByRange[RangeIndex].IsEmpty()
                && CanConnect(Room, OpeningRef.OpeningIndex, CorridorTemplates[CorridorRanges[RangeIndex].First], 0))
            {
                RangeIndices.Add(RangeIndex);
            }
        }
        if (RangeIndices.IsEmpty()) { continue; }
        Frontier.Add({OpeningRef, MoveTemp(RangeIndices)});
    }
    return Frontier;
}

bool FDungeonLayoutSolver::CanPlaceTogether(const FDungeonSolverProposal& Left, const FDungeonSolverProposal& Right) const
{
    if (Occupied.Num() + Left.Occupied.Num() + Right.Occupied.Num() > FDungeonCellSet::MaxCells) { return false; }
    for (FIntPoint Cell : Right.Occupied)
    {
        if (Left.Occupied.Contains(Cell) || Left.Reserved.Contains(Cell)) { return false; }
    }
    for (FIntPoint Cell : Right.Reserved)
    {
        if (Left.Occupied.Contains(Cell) || Left.Reserved.Contains(Cell)) { return false; }
    }
    // Both chains attach to the parent. They must not open an unrecorded seam with one another.
    const FIntPoint Neighbors[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto& Cell : Right.Walk)
    {
        for (FIntPoint Direction : Neighbors) { if (Left.Walk.Contains(Cell.Key + Direction)) { return false; } }
    }
    return true;
}

static FIntPoint DungeonLayoutWorldSize(const FDungeonLayoutInstance& Room)
{
    const FIntRect Bounds = Room.Data.Grid.WalkCells.GetBounds();
    return Room.GridTransform.QuarterTurns % 2 == 0 ? Bounds.Size() : FIntPoint(Bounds.Height(), Bounds.Width());
}

bool FDungeonLayoutSolver::GrowWings(bool bFirstManual, bool bSecondManual)
{
    const auto LeftTargets = FindGrowthTargets(bFirstManual ? ManualTemplates : ProceduralTemplates);
    const auto OtherTargets = bFirstManual != bSecondManual
        ? FindGrowthTargets(bSecondManual ? ManualTemplates : ProceduralTemplates) : TArray<TArray<FDungeonGrowthTarget>>();
    const auto& RightTargets = bFirstManual == bSecondManual ? LeftTargets : OtherTargets;
    const auto Pairs = FindWingPairs(LeftTargets, RightTargets);
    if (Pairs.IsEmpty()) { return false; }
    FDungeonSolverProposal BestLeft, BestRight;
    double BestError = TNumericLimits<double>::Max();
    for (int32 Attempt = 0; Attempt < Settings.CandidateBudget; ++Attempt)
    {
        ++Layout.Attempts;
        const FDungeonWingPair& Pair = Pairs[Random.RandRange(0, Pairs.Num() - 1)];
        const int32 CorridorIndex = CorridorRanges[Pair.RangeIndex].First
            + Random.RandRange(0, Settings.MaxCorridorLength - Settings.MinCorridorLength);
        const auto& LeftChoices = LeftTargets[Pair.RangeIndex];
        const auto& RightChoices = RightTargets[Pair.RangeIndex];
        const auto& Left = LeftChoices[Random.RandRange(0, LeftChoices.Num() - 1)];
        // Repeating a procedural footprint deliberately gives two wings the same dimensions.
        const auto& Right = !bFirstManual && !bSecondManual ? Left : RightChoices[Random.RandRange(0, RightChoices.Num() - 1)];
        if (bFirstManual && Left.Room->Entity == Right.Room->Entity) { continue; }
        FDungeonSolverProposal A, B;
        if (!ProposeGrowth(Pair.Left, *Left.Room, Left.OpeningIndex, CorridorTemplates[CorridorIndex], A)
            || !ProposeGrowth(Pair.Right, *Right.Room, Right.OpeningIndex, CorridorTemplates[CorridorIndex], B)) { continue; }
        const FDungeonSolverRoom& Room = Rooms[Pair.Left.RoomIndex];
        const FDungeonLayoutInstance& Parent = Layout.Instances[Room.Instance];
        const FDungeonOpeningFrame Entry = Parent.GetOpeningFrame(Room.Entry);
        const FVector2D Side(Parent.GetOpeningFrame(Pair.Left.OpeningIndex).Outward);
        const FVector2D CenterA = DungeonLayoutCenter(A.Parts.Last().Instance);
        const FVector2D AxisPoint = FVector2D(Entry.CenterTwice) * 0.5;
        const double Radius = FVector2D::DotProduct(CenterA - AxisPoint, Side);
        const FVector2D CenterB = DungeonLayoutCenter(B.Parts.Last().Instance);
        const double Offset = FVector2D::Distance(CenterA - Side * (2 * Radius), CenterB);
        // Allow small offsets for off-center authored openings, but require a recognizable pair.
        if (Radius <= 0 || Offset > FMath::Max(2.0, Radius * 0.3)) { continue; }
        const FIntPoint SizeDelta = DungeonLayoutWorldSize(A.Parts.Last().Instance) - DungeonLayoutWorldSize(B.Parts.Last().Instance);
        const double Error = Offset + 0.5 * (FMath::Abs(SizeDelta.X) + FMath::Abs(SizeDelta.Y));
        if (Error >= BestError || !CanPlaceTogether(A, B)) { continue; }
        BestLeft = MoveTemp(A);
        BestRight = MoveTemp(B);
        BestError = Error;
        if (Error < UE_SMALL_NUMBER) { break; }
    }
    if (BestLeft.Parts.IsEmpty()) { return false; }
    Commit(MoveTemp(BestLeft));
    Commit(MoveTemp(BestRight));
    ++Layout.WingPairs;
    return true;
}

bool FDungeonLayoutSolver::Grow(bool bManual, bool bAxial)
{
    const auto TargetsByRange = FindGrowthTargets(bManual ? ManualTemplates : ProceduralTemplates);
    const TArray<FGrowthOpening> Frontier = FindGrowthOpenings(FindFreeOpenings(), TargetsByRange);
    if (Frontier.IsEmpty()) { return false; }
    const bool bBranch = Random.FRand() < Settings.Branching;
    FDungeonSolverProposal Best;
    bool bBestForward = false;
    for (int32 Attempt = 0; Attempt < Settings.CandidateBudget; ++Attempt)
    {
        ++Layout.Attempts;
        const FGrowthOpening& Candidate = Frontier[Random.RandRange(0, Frontier.Num() - 1)];
        const FDungeonSolverRoom& Room = Rooms[Candidate.Source.RoomIndex];
        const FDungeonLayoutInstance& Parent = Layout.Instances[Room.Instance];
        const int32 RangeIndex = Candidate.RangeIndices[Random.RandRange(0, Candidate.RangeIndices.Num() - 1)];
        const int32 CorridorIndex = CorridorRanges[RangeIndex].First + Random.RandRange(0, CorridorRanges[RangeIndex].Count - 1);
        const auto& Targets = TargetsByRange[RangeIndex];
        const auto& Target = Targets[Random.RandRange(0, Targets.Num() - 1)];
        FDungeonSolverProposal Proposal;
        if (!ProposeGrowth(Candidate.Source, *Target.Room, Target.OpeningIndex, CorridorTemplates[CorridorIndex], Proposal)) { continue; }
        const FVector2D Center = DungeonLayoutCenter(Proposal.Parts.Last().Instance);
        Proposal.Score = (bBranch ? Parent.Depth : -Parent.Depth) * 2.0 + Random.FRandRange(0, 4) + Center.Size() * 0.07;
        bool bForward = false;
        if (bAxial)
        {
            const FDungeonOpeningFrame Entrance = Parent.GetOpeningFrame(Room.Entry);
            const FVector2D Forward(Entrance.Outward * -1);
            const FVector2D Offset = Center - FVector2D(Entrance.CenterTwice) * 0.5;
            bForward = Parent.GetOpeningFrame(Candidate.Source.OpeningIndex).Outward == Entrance.Outward * -1 && (Offset | Forward) > 0;
            if (bForward) { Proposal.Score += FMath::Abs(Offset ^ Forward); }
        }
        if ((bForward && !bBestForward) || (bForward == bBestForward && Proposal.Score < Best.Score))
        {
            Best = MoveTemp(Proposal);
            bBestForward = bForward;
        }
    }
    if (Best.Parts.IsEmpty()) { return false; }
    Commit(MoveTemp(Best));
    return true;
}

void FDungeonLayoutSolver::Release(FRoomOpeningRef OpeningRef)
{
    const FDungeonSolverRoom& Room = Rooms[OpeningRef.RoomIndex];
    const FDungeonLayoutInstance& Instance = Layout.Instances[Room.Instance];
    const FDungeonEntityOpening& Opening = Instance.Data.Openings[OpeningRef.OpeningIndex];
    for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
    {
        const FIntPoint Cell = Instance.GridTransform.TransformCell(Opening.GetOutsideCell(Offset));
        Reserved.Remove(Cell);
    }
}

void FDungeonLayoutSolver::Commit(FDungeonSolverProposal&& Proposal)
{
    FDungeonLayoutEndpoint Previous{Rooms[Proposal.Source.RoomIndex].Instance, Proposal.Source.OpeningIndex};
    const bool bLoop = Proposal.Target.RoomIndex != INDEX_NONE;
    Release(Proposal.Source);
    if (bLoop) { Release(Proposal.Target); }
    for (FDungeonSolverPart& Part : Proposal.Parts)
    {
        const int32 Index = Layout.Instances.Add(MoveTemp(Part.Instance));
        FDungeonLayoutInstance& Instance = Layout.Instances[Index];
        Layout.Connect(Previous, {Index, Part.Entry});
        if (Instance.Data.GetFamilyTag() == DungeonCraftTag_EntityRoom)
        {
            FDungeonSolverRoom State;
            State.Instance = Index;
            State.Entry = Part.Entry;
            Rooms.Add(MoveTemp(State));
        }
        Previous = {Index, Part.Exit};
    }
    if (bLoop)
    {
        Layout.Connect(Previous, {Rooms[Proposal.Target.RoomIndex].Instance, Proposal.Target.OpeningIndex});
    }
    Occupied.Append(Proposal.Occupied);
    for (const auto& Cell : Proposal.Walk) { Walk.Add(Cell.Key); }
    Reserved.Append(Proposal.Reserved);
}

static TArray<FDungeonCorridorParameters> DungeonLayoutRoutes(FIntPoint Center, FIntPoint Outward,
    int32 Width, const FDungeonGenerationSettings& Settings)
{
    TArray<FDungeonCorridorParameters> Result;
    for (int32 Turns = 0; Turns <= Settings.MaxCorridorTurns; ++Turns)
    {
        for (int32 Pattern = 0; Pattern < (1 << Turns); ++Pattern)
        {
            FDungeonGridTransform CornerPose;
            TArray<FIntPoint> Directions;
            FDungeonCorridorParameters Parameters;
            Parameters.Segments.SetNum(Turns + 1);
            for (int32 Index = 0; Index <= Turns; ++Index)
            {
                Directions.Add(CornerPose.TransformDirection(FIntPoint(1, 0)));
                if (Index == Turns) { Parameters.Segments[Index].TurnAfter = EDungeonCorridorTurn::None; break; }
                const bool bLeft = (Pattern & (1 << Index)) == 0;
                Parameters.Segments[Index].TurnAfter = bLeft ? EDungeonCorridorTurn::Left : EDungeonCorridorTurn::Right;
                CornerPose = Parameters.Segments[Index].GetTurnExit(CornerPose, Width);
            }
            if (CornerPose.TransformDirection(FIntPoint(1, 0)) != Outward) { continue; }
            const FIntPoint Fixed = CornerPose.TransformPointTwice(FIntPoint(0, -Width));
            const FIntPoint Delta = Center - Fixed;
            if (Delta.X % 2 != 0 || Delta.Y % 2 != 0) { continue; }
            const FIntPoint Distance(Delta.X / 2, Delta.Y / 2);
            const int32 Variants = Turns == 2 ? Settings.MaxCorridorLength : 1;
            for (int32 Variant = 1; Variant <= Variants; ++Variant)
            {
                FIntPoint Remaining = Distance;
                if (Turns == 2)
                {
                    Parameters.Segments[0].Length = Variant;
                    Remaining -= Directions[0] * Variant;
                }
                if (Turns == 0)
                {
                    if (Remaining.Y != 0) { continue; }
                    Parameters.Segments[0].Length = Remaining.X;
                }
                else
                {
                    const int32 A = Turns - 1;
                    const int32 B = Turns;
                    Parameters.Segments[A].Length = Remaining.X * Directions[A].X + Remaining.Y * Directions[A].Y;
                    Parameters.Segments[B].Length = Remaining.X * Directions[B].X + Remaining.Y * Directions[B].Y;
                }
                int32 Length = 0;
                bool bPositive = true;
                for (const FDungeonCorridorSegment& Segment : Parameters.Segments)
                {
                    bPositive &= Segment.Length > 0;
                    Length += Segment.Length;
                }
                if (bPositive && Length >= Settings.MinCorridorLength && Length <= Settings.MaxCorridorLength) { Result.Add(Parameters); }
            }
        }
    }
    return Result;
}

bool FDungeonLayoutSolver::GetLoopEnd(const FDungeonLayoutInstance& Room, int32 Opening, FDoorChoice Door,
    FDungeonOpeningFrame& End) const
{
    End = Room.GetOpeningFrame(Opening);
    if (Door.TemplateIndex == INDEX_NONE) { return true; }
    const auto& Openings = DoorTemplates[Door.TemplateIndex].Data.Openings;
    FDungeonGridTransform DoorPose;
    if (!Openings[Door.RoomSide].GetFrame().AlignTo(End, DoorPose)) { return false; }
    End = Openings[1 - Door.RoomSide].GetFrame().Transformed(DoorPose);
    return true;
}

bool FDungeonLayoutSolver::TryLoop(FRoomOpeningRef Source, FRoomOpeningRef Target, int32 FirstStraightIndex,
    FDungeonSolverProposal& Proposal)
{
    const FDungeonLayoutInstance& A = Layout.Instances[Rooms[Source.RoomIndex].Instance];
    const FDungeonLayoutInstance& B = Layout.Instances[Rooms[Target.RoomIndex].Instance];
    const FDungeonLayoutInstance& Shortest = CorridorTemplates[FirstStraightIndex];
    FDoorChoice StartDoor, EndDoor;
    if (!ChooseDoor(A, Source.OpeningIndex, Shortest, 0, StartDoor)
        || !ChooseDoor(B, Target.OpeningIndex, Shortest, 1, EndDoor)) { return false; }
    FDungeonOpeningFrame Start, End;
    FDungeonGridTransform CorridorPose;
    if (!GetLoopEnd(A, Source.OpeningIndex, StartDoor, Start) || !GetLoopEnd(B, Target.OpeningIndex, EndDoor, End)
        || !Shortest.Data.Openings[0].GetFrame().AlignTo(Start, CorridorPose)) { return false; }
    const FDungeonOpeningFrame LocalEnd = End.Transformed(CorridorPose.Inverse());
    const auto Routes = DungeonLayoutRoutes(LocalEnd.CenterTwice, LocalEnd.Outward * -1, Shortest.Entity->Corridor.Width, Settings);
    const TSet<FIntPoint> Released = ReleasedCells(Source, Target);
    for (const FDungeonCorridorParameters& Route : Routes)
    {
        ++Layout.Attempts;
        FDungeonSolverProposal Pending;
        Pending.Source = Source;
        Pending.Target = Target;
        const bool bStraight = Route.Segments.Num() == 1;
        FDungeonLayoutInstance Bend;
        FText Error;
        if (!bStraight && !BuildTemplate(Shortest.Entity.Get(), FDungeonSeed::Default, Route, Bend, Error)) { continue; }
        const auto& Corridor = bStraight
            ? CorridorTemplates[FirstStraightIndex + (Route.Segments[0].Length - Settings.MinCorridorLength)]
            : Bend;
        if (!AppendPassage(Pending, Corridor, StartDoor, EndDoor, Released)) { continue; }
        const FDungeonSolverPart& Last = Pending.Parts.Last();
        if (!DungeonLayoutCanMatch(Last.Instance, Last.Exit, B, Target.OpeningIndex)
            || !Last.Instance.GetOpeningFrame(Last.Exit).IsAlignedWith(B.GetOpeningFrame(Target.OpeningIndex))) { continue; }
        B.AddOpeningEdges(Target.OpeningIndex, Pending.Seams);
        if (!CheckSeams(Pending)) { continue; }
        Proposal = MoveTemp(Pending);
        return true;
    }
    return false;
}

void FDungeonLayoutSolver::AddLoops()
{
    struct FPair
    {
        FRoomOpeningRef A;
        FRoomOpeningRef B;
        int32 Distance{0};
    };
    int32 Loop = 0;
    for (; Loop < Settings.LoopCount; ++Loop)
    {
        const TArray<FRoomOpeningRef> Openings = FindFreeOpenings();
        TArray<FPair> Pairs;
        for (int32 A = 0; A < Openings.Num(); ++A)
        {
            for (int32 B = A + 1; B < Openings.Num(); ++B)
            {
                if (Openings[A].RoomIndex == Openings[B].RoomIndex) { continue; }
                const FDungeonLayoutInstance& Left = Layout.Instances[Rooms[Openings[A].RoomIndex].Instance];
                const FDungeonLayoutInstance& Right = Layout.Instances[Rooms[Openings[B].RoomIndex].Instance];
                if (Left.Data.Openings[Openings[A].OpeningIndex].WidthInCells != Right.Data.Openings[Openings[B].OpeningIndex].WidthInCells) { continue; }
                const FIntPoint Delta = Left.GetOpeningFrame(Openings[A].OpeningIndex).CenterTwice
                    - Right.GetOpeningFrame(Openings[B].OpeningIndex).CenterTwice;
                const int32 Distance = FMath::Abs(Delta.X) + FMath::Abs(Delta.Y);
                if (Distance > 2 * (Settings.MaxCorridorLength + Settings.MaxCorridorTurns * 4 + 2)) { continue; }
                Pairs.Add({Openings[A], Openings[B], Distance});
            }
        }
        Pairs.StableSort([](const FPair& A, const FPair& B) { return A.Distance < B.Distance; });
        bool bAdded = false;
        int32 Tried = 0;
        for (const FPair& Pair : Pairs)
        {
            if (Tried++ >= Settings.CandidateBudget * 2) { break; }
            for (const auto& Range : CorridorRanges)
            {
                FDungeonSolverProposal Proposal;
                if (TryLoop(Pair.A, Pair.B, Range.First, Proposal)) { Commit(MoveTemp(Proposal)); bAdded = true; break; }
            }
            if (bAdded) { break; }
        }
        if (!bAdded) { break; }
    }
    if (Loop < Settings.LoopCount)
    {
        Layout.Warnings.Add(FText::Format(FText::FromString(TEXT("Placed {0} of {1} target loops. Other free openings were sealed; this layout remains connected.")),
            FText::AsNumber(Loop), FText::AsNumber(Settings.LoopCount)));
    }
}

bool FDungeonLayoutSolver::Finish(FText& Error)
{
    // The unused opening cells become walls. They are reserved separately from placed cells.
    if (Occupied.Num() + Reserved.Num() > FDungeonCellSet::MaxCells)
    {
        Error = FText::FromString(TEXT("The dungeon exceeds 65536 occupied cells."));
        return false;
    }
    if (!Algo::AllOf(Occupied, FDungeonCellSet::IsInBounds) || !Algo::AllOf(Reserved, FDungeonCellSet::IsInBounds))
    {
        Error = FText::FromString(TEXT("The dungeon exceeds the grid coordinate limit."));
        return false;
    }
    for (FDungeonLayoutInstance& Instance : Layout.Instances)
    {
        if (!FDungeonCellSet::IsInBounds(Instance.GridTransform.Origin))
        {
            Error = FText::Format(FText::FromString(TEXT("The grid origin of '{0}' is outside the coordinate limit.")),
                FText::FromString(Instance.Entity->GetPathName()));
            return false;
        }
        const FGameplayTag Family = Instance.Data.GetFamilyTag();
        if (!FDungeonRoomDecorations::SupportsFloor(Family)) { continue; }

        TArray<int32> Sealed;
        if (Family == DungeonCraftTag_EntityRoom)
        {
            Sealed = Instance.GetUnusedOpenings();
            if (!FDungeonEntityBuilder::SealRoomOpenings(Instance.Entity->RoomParts, Sealed, Instance.Data, Error))
            {
                Error = FText::Format(FText::FromString(TEXT("Cannot seal {0}: {1}")), Instance.Entity->DisplayName, Error);
                return false;
            }
        }
        if (!Instance.Entity->Decorations.bEnabled) { continue; }
        const uint32 PositionSeed = HashCombineFast(Layout.Seed, GetTypeHash(Instance.GridTransform.Origin));
        if (Family == DungeonCraftTag_EntityCorridor)
        {
            // Reused passage templates get a reproducible preview seed for each placed corridor.
            Instance.Seed = 1 + static_cast<int32>(PositionSeed % MAX_int32);
        }
        const int32 DecorSeed = Instance.bManualRoom ? static_cast<int32>(PositionSeed) : Instance.Seed;
        if (!FDungeonEntityBuilder::BuildDecorations(Instance.Entity->Decorations, DecorSeed, Sealed, Instance.Data, Error))
        {
            Error = FText::Format(FText::FromString(TEXT("Cannot decorate {0}: {1}")), Instance.Entity->DisplayName, Error);
            return false;
        }
        // Two copies of a procedural template still get distinct brush strokes in the same dungeon.
        Instance.Data.VegetationSeed = HashCombineFast(PositionSeed,Instance.Seed);
    }
    Error = FText::GetEmpty();
    return true;
}

bool FDungeonLayoutSolver::Run(const TMap<const UDungeonEntity*, FDungeonEntityInstanceData>& FixedTemplates,
    FDungeonLayout& Result, FText& Error)
{
    if (!Prepare(FixedTemplates, Error)) { return false; }
    bool bFirstManual = TargetManualRooms == TargetRooms;
    const TArray<FDungeonLayoutInstance>* FirstTemplates = bFirstManual ? &ManualTemplates : &ProceduralTemplates;
    TArray<int32> FirstChoices;
    const auto FindFirst = [&FirstChoices, this](const TArray<FDungeonLayoutInstance>& Templates)
    {
        for (int32 Index = 0; Index < Templates.Num(); ++Index)
        {
            if (Templates[Index].Data.Openings.Num() >= (TargetRooms > 2 ? 2 : 1)) { FirstChoices.Add(Index); }
        }
    };
    FindFirst(*FirstTemplates);
    if (FirstChoices.IsEmpty() && !bFirstManual && TargetManualRooms > 0)
    {
        bFirstManual = true;
        FirstTemplates = &ManualTemplates;
        FindFirst(*FirstTemplates);
    }
    if (FirstChoices.IsEmpty())
    {
        Error = FText::FromString(TEXT("No starting room has enough openings. Increase its opening range or add another room asset."));
        return false;
    }
    FDungeonLayoutInstance First = (*FirstTemplates)[FirstChoices[Random.RandRange(0, FirstChoices.Num() - 1)]];
    First.GridTransform.QuarterTurns = Random.RandRange(0, 3);
    FDungeonSolverProposal Initial;
    for (const FIntPoint Cell : First.Data.Grid.GetOccupiedCells().Positions) { Initial.Occupied.Add(First.GridTransform.TransformCell(Cell)); }
    if (!ReserveRoom(Initial, First, INDEX_NONE, {}))
    {
        Error = FText::FromString(TEXT("Starting room openings have overlapping or blocked sealing cells."));
        return false;
    }
    Occupied = MoveTemp(Initial.Occupied);
    Reserved = MoveTemp(Initial.Reserved);
    for (const FIntPoint Cell : First.Data.Grid.WalkCells.Positions) { Walk.Add(First.GridTransform.TransformCell(Cell)); }
    Layout.Instances.Add(MoveTemp(First));
    FDungeonSolverRoom Root;
    Root.Instance = 0;
    Rooms.Add(MoveTemp(Root));
    TArray<bool> Plan;
    for (int32 Index = bFirstManual ? 1 : 0; Index < TargetManualRooms; ++Index) { Plan.Add(true); }
    while (Plan.Num() < TargetRooms - 1) { Plan.Add(false); }
    for (int32 Index = Plan.Num() - 1; Index > 0; --Index) { Plan.Swap(Index, Random.RandRange(0, Index)); }
    for (int32 Step = 0; Step < Plan.Num(); ++Step)
    {
        const bool bManual = Plan[Step];
        const bool bArchitectural = Random.FRand() < Settings.LocalSymmetry;
        if (bArchitectural && Plan.IsValidIndex(Step + 1) && GrowWings(bManual, Plan[Step + 1]))
        {
            ++Step;
            continue;
        }
        if (!Grow(bManual, bArchitectural))
        {
            Error = FText::Format(FText::FromString(TEXT("Placed {0}/{1} rooms ({2}/{3} manual). No compatible, collision-free {4} room fit the remaining frontier. Check opening tags, widths and corridor limits, or increase the search budget.")),
                FText::AsNumber(Rooms.Num()), FText::AsNumber(TargetRooms), FText::AsNumber(Layout.GetCounts().ManualRooms),
                FText::AsNumber(TargetManualRooms), FText::FromString(bManual ? TEXT("manual") : TEXT("procedural")));
            return false;
        }
    }
    AddLoops();
    if (!Finish(Error)) { return false; }
    Result = MoveTemp(Layout);
    return true;
}

bool FDungeonGenerator::Generate(const UDungeonDefinition& Definition, int32 Seed, FDungeonLayout& Result, FText& Error)
{
    if (Seed < 1)
    {
        Error = FText::FromString(TEXT("Dungeon Seed must be a positive integer."));
        return false;
    }
    TMap<const UDungeonEntity*, FDungeonEntityInstanceData> FixedTemplates;
    if (!Definition.ValidateConfiguration(Error, &FixedTemplates)) { return false; }
    FRandomStream Random(Seed);
    const int32 RoomCount = Random.RandRange(Definition.Settings.MinRooms, Definition.Settings.MaxRooms);
    const int32 ManualCount = Random.RandRange(Definition.Settings.MinManualRooms, FMath::Min(RoomCount, Definition.Settings.MaxManualRooms));
    for (int32 Retry = 0; Retry < Definition.Settings.RetryCount; ++Retry)
    {
        FDungeonLayoutSolver Solver(Definition, Seed, Retry, RoomCount, ManualCount);
        if (Solver.Run(FixedTemplates, Result, Error)) { return true; }
    }
    Error = FText::Format(FText::FromString(TEXT("Generation failed after {0} attempts with seed {1}. {2}")),
        FText::AsNumber(Definition.Settings.RetryCount), FText::AsNumber(Seed), Error);
    return false;
}
