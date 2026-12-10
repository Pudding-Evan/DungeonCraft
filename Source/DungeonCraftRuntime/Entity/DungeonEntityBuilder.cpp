#include "Entity/DungeonEntityBuilder.h"

#include "Entity/DungeonEntity.h"
#include "Generation/DungeonSeed.h"

static bool DungeonBuildError(FText& Error, const TCHAR* Message)
{
    Error = FText::FromString(Message);
    return false;
}

static bool DungeonBuildHasType(const FDungeonElementPlacement& Placement, FGameplayTag RequiredTag)
{
    return IsValid(Placement.Element.Get()) && Placement.Element->Tags.HasTag(RequiredTag)
        && Placement.GetTypeTag().MatchesTag(RequiredTag)
        && Placement.LocalTransform.IsValid();
}

static void DungeonBuildPlace(const FDungeonElementPlacement& Source, FIntPoint Cell, double Size, double Yaw,
    TArray<FDungeonElementPlacement>& Placements)
{
    FDungeonElementPlacement& Placement = Placements.Add_GetRef(Source);
    const FVector Center((Cell.X + 0.5) * Size, (Cell.Y - 0.5) * Size, 0);
    Placement.LocalTransform = Source.LocalTransform * FTransform(FRotator(0, Yaw, 0), Center);
}

bool FDungeonEntityBuilder::ValidatePlacements(const TArray<FDungeonElementPlacement>& Placements, FText& Error)
{
    for (int32 Index = 0; Index < Placements.Num(); ++Index)
    {
        const FDungeonElementPlacement& Placement = Placements[Index];
        const UDungeonElement* Element = Placement.Element.Get();
        FText Reason;
        if (!IsValid(Element))
        {
            Reason = FText::FromString(TEXT("Choose a valid element asset."));
        }
        else if (Element->ValidateConfiguration(Reason)
            && ((Placement.TypeTagOverride.IsValid() && !FDungeonCraftTags::IsElementType(Placement.TypeTagOverride))
                || !Placement.LocalTransform.IsValid()))
        {
            Reason = FText::FromString(TEXT("Set a valid element type tag override and transform."));
        }
        if (!Reason.IsEmpty())
        {
            Error = FText::Format(FText::FromString(TEXT("Placement {0} ({1}): {2}")),
                FText::AsNumber(Index + 1), FText::FromString(GetPathNameSafe(Element)), Reason);
            return false;
        }
    }
    return true;
}

bool FDungeonEntityBuilder::Build(const UDungeonEntity& Entity, FDungeonEntityInstanceData& Result, FText& Error)
{
    return Build(Entity, {FDungeonSeed::Default, Entity.CorridorPreview}, Result, Error);
}

bool FDungeonEntityBuilder::Build(const UDungeonEntity& Entity, const FDungeonEntityBuildParameters& Parameters,
    FDungeonEntityInstanceData& Result, FText& Error)
{
    Error = FText::GetEmpty();
    if (Parameters.Seed < 1)
    {
        return DungeonBuildError(Error, TEXT("Seed must be a positive integer."));
    }
    if (Entity.CellSize < 1 || Entity.CellSize > 10000)
    {
        return DungeonBuildError(Error, TEXT("Cell Size must be between 1 and 10000 cm."));
    }
    const FGameplayTag Family = Entity.GetFamilyTag();
    if (!Family.IsValid())
    {
        Error = FText::Format(FText::FromString(TEXT("Entity '{0}' needs exactly one Room, Corridor or Door family under Craft.Entities.")),
            FText::FromString(Entity.GetPathName()));
        return false;
    }
    if (!Entity.IsManualRoom() && !Entity.Openings.IsEmpty())
    {
        return DungeonBuildError(Error, TEXT("Generated entities store Opening Rules. Clear authored Openings from this entity."));
    }
    FDungeonEntityInstanceData Pending;
    Pending.CellSize = Entity.CellSize;
    Pending.Tags = Entity.Tags;

    if (Family == DungeonCraftTag_EntityRoom)
    {
        if (Entity.IsManualRoom())
        {
            Pending.Placements = Entity.Placements;
            if (!Entity.BuildEditedGrid(INDEX_NONE, Pending.Grid, Error)) { return false; }
            Pending.Openings = Entity.Openings;
        }
        else if (Entity.RoomMode != EDungeonRoomMode::Procedural)
        {
            return DungeonBuildError(Error, TEXT("Choose a room mode."));
        }
        else if (!BuildRoom(Entity, Parameters.Seed, Pending, Error))
        {
            return false;
        }
    }
    else if (Family == DungeonCraftTag_EntityCorridor)
    {
        if (!BuildCorridor(Entity, Parameters.Corridor, Pending, Error)) { return false; }
    }
    else if (!BuildDoor(Entity, Pending, Error)) { return false; }

    if (!Pending.Grid.IsValid())
    {
        return DungeonBuildError(Error, TEXT("The layout has overlapping or invalid cells."));
    }
    if (!ValidateOpenings(Pending.Grid.WalkCells, Pending.Openings, Error)) { return false; }
    if (!ValidatePlacements(Pending.Placements, Error)) { return false; }
    if (!Parameters.bDeferDecorations
        && !BuildDecorations(Entity.Decorations, Parameters.Seed, {}, Pending, Error)) { return false; }
    Result = MoveTemp(Pending);
    return true;
}

FDungeonEntityGrid FDungeonEntityBuilder::MakePassageGrid(int32 Width, int32 Length)
{
    FDungeonEntityGrid Grid;
    for (int32 X = 0; X < Length; ++X)
    {
        for (int32 Y = 1 - Width; Y <= 0; ++Y) { Grid.WalkCells.Positions.Add(FIntPoint(X, Y)); }
    }

    return Grid;
}

TArray<FDungeonEntityOpening> FDungeonEntityBuilder::MakePassageOpenings(int32 Width, int32 Length, bool bCorner,
    const FDungeonOpeningRules& Rules)
{
    return {Rules.MakeOpening(FIntPoint(0, 1 - Width), FIntPoint(-1, 0), Width),
        Rules.MakeOpening(bCorner ? FIntPoint::ZeroValue : FIntPoint(Length - 1, 1 - Width),
            bCorner ? FIntPoint(0, 1) : FIntPoint(1, 0), Width)};
}

bool FDungeonEntityBuilder::BuildDoor(const UDungeonEntity& Entity, FDungeonEntityInstanceData& Result, FText& Error)
{
    const FDungeonDoorRules& Rules = Entity.DoorRules;
    if (Rules.Width < 1 || Rules.Width > 2 || !Entity.OpeningRules.IsValid())
    {
        return DungeonBuildError(Error, TEXT("Set a one- or two-cell door width and configure Opening Rules with a Tag and Allowed Tags."));
    }
    if (!DungeonBuildHasType(Rules.Floor, DungeonCraftTag_ElementFloor)
        || !DungeonBuildHasType(Rules.Door, DungeonCraftTag_ElementDoor))
    {
        return DungeonBuildError(Error, TEXT("Choose a Floor and Door."));
    }
    constexpr double Tolerance = 0.1;
    if (Rules.DoorFootprint.ContainsNaN() || Rules.DoorFootprint.X <= 0 || Rules.DoorFootprint.X > Entity.CellSize + Tolerance
        || Rules.DoorFootprint.Y > Rules.Width * Entity.CellSize + Tolerance
        || Rules.DoorFootprint.Y <= (Rules.Width - 1) * Entity.CellSize)
    {
        return DungeonBuildError(Error, TEXT("Choose a door that fits the selected width."));
    }
    Result.Grid = MakePassageGrid(Rules.Width, 1);
    Result.Openings = MakePassageOpenings(Rules.Width, 1, false, Entity.OpeningRules);
    for (int32 Y = 1 - Rules.Width; Y <= 0; ++Y)
    {
        DungeonBuildPlace(Rules.Floor, FIntPoint(0, Y), Entity.CellSize, 0, Result.Placements);
    }
    FDungeonElementPlacement& Door = Result.Placements.Add_GetRef(Rules.Door);
    Door.LocalTransform.AddToTranslation(FVector(Entity.CellSize * 0.5, -Entity.CellSize * 0.5 * Rules.Width, 0));
    return true;
}

static bool DungeonBuildAppendPart(const FDungeonEntityInstanceData& Part, int32 EntryIndex, const FDungeonGridTransform& Pose,
    FDungeonEntityInstanceData& Result, TSet<FIntPoint>& Occupied, FText& Error)
{
    const auto AppendCells = [&](const FDungeonCellSet& Source, FDungeonCellSet& Target)
    {
        for (const FIntPoint Cell : Source.Positions)
        {
            const FIntPoint Moved = Pose.TransformCell(Cell);
            if (Occupied.Contains(Moved))
            {
                return DungeonBuildError(Error, TEXT("The corridor overlaps itself."));
            }
            if (Target.Positions.Num() >= FDungeonCellSet::MaxCells)
            {
                return DungeonBuildError(Error, TEXT("The corridor exceeds the occupied cell limit."));
            }
            Occupied.Add(Moved);
            Target.Positions.Add(Moved);
        }
        return true;
    };
    if (!AppendCells(Part.Grid.WalkCells, Result.Grid.WalkCells)
        || !AppendCells(Part.Grid.BorderCells, Result.Grid.BorderCells)
        || !AppendCells(Part.Grid.PlacementCells, Result.Grid.PlacementCells))
    {
        return false;
    }
    const FTransform Transform = Pose.ToWorldTransform(Result.CellSize);
    for (const FDungeonElementPlacement& Source : Part.Placements)
    {
        FDungeonElementPlacement& Placed = Result.Placements.Add_GetRef(Source);
        Placed.LocalTransform = Source.LocalTransform * Transform;
    }
    if (Result.Openings.IsEmpty())
    {
        Result.Openings.Add(Part.Openings[EntryIndex].Transformed(Pose));
        Result.Openings.AddDefaulted();
    }
    Result.Openings[1] = Part.Openings[1 - EntryIndex].Transformed(Pose);
    return true;
}

bool FDungeonEntityBuilder::BuildCorridor(const UDungeonEntity& Entity, const FDungeonCorridorParameters& Parameters,
    FDungeonEntityInstanceData& Result, FText& Error)
{
    const FDungeonCorridorRules& Rules = Entity.Corridor;
    if (Rules.Width < 1 || Rules.Width > 2 || !Entity.OpeningRules.IsValid())
    {
        return DungeonBuildError(Error, TEXT("Set a one- or two-cell corridor width and configure Opening Rules with a Tag and Allowed Tags."));
    }
    if (Parameters.Segments.IsEmpty() || Parameters.Segments.Num() > MaxCorridorLength)
    {
        return DungeonBuildError(Error, TEXT("Add at least one straight segment within the 64-cell limit."));
    }

    int64 TotalLength = 0;
    for (int32 Index = 0; Index < Parameters.Segments.Num(); ++Index)
    {
        const FDungeonCorridorSegment& Segment = Parameters.Segments[Index];
        const bool bLast = Index == Parameters.Segments.Num() - 1;
        TotalLength += Segment.Length;
        if (Segment.Length < 1 || TotalLength > MaxCorridorLength
            || (bLast ? Segment.TurnAfter != EDungeonCorridorTurn::None
                : Segment.TurnAfter != EDungeonCorridorTurn::Left && Segment.TurnAfter != EDungeonCorridorTurn::Right))
        {
            Error = FText::Format(FText::FromString(TEXT("Segment {0} needs a positive length and a turn only between segments. Limit: 64 straight cells.")),
                FText::AsNumber(Index + 1));
            return false;
        }
    }

    FDungeonEntityInstanceData Parts[FDungeonCorridorRules::PartCount];
    for (int32 Index = 0; Index < FDungeonCorridorRules::PartCount; ++Index)
    {
        const FDungeonCorridorPart& Source = Rules.Parts[Index];
        FDungeonEntityInstanceData& Part = Parts[Index];
        const bool bCorner = Index == FDungeonCorridorRules::Corner;
        const int32 Length = bCorner ? Rules.Width : Index == FDungeonCorridorRules::Short ? 1 : 3;
        Part.Tags = Entity.Tags;
        Part.CellSize = Entity.CellSize;
        Part.Openings = MakePassageOpenings(Rules.Width, Length, bCorner, Entity.OpeningRules);
        Part.Placements = Source.Placements;
        const bool bHasFloor = Part.Placements.ContainsByPredicate([](const FDungeonElementPlacement& Placement)
            { return Placement.GetTypeTag().MatchesTag(DungeonCraftTag_ElementFloor); });
        if (!bHasFloor || !Entity.BuildEditedGrid(Index, Part.Grid, Error) || !ValidatePlacements(Part.Placements, Error))
        {
            const TCHAR* Names[] = {TEXT("1 Cell"), TEXT("3 Cells"), TEXT("Corner")};
            const FText Reason = Error.IsEmpty()
                ? FText::FromString(TEXT("Add a floor and check the occupied cells.")) : Error;
            Error = FText::Format(FText::FromString(TEXT("{0}: {1}")), FText::FromString(Names[Index]), Reason);
            return false;
        }
    }

    TSet<FIntPoint> Occupied;
    FDungeonGridTransform Pose;
    for (int32 Index = 0; Index < Parameters.Segments.Num(); ++Index)
    {
        const FDungeonCorridorSegment& Segment = Parameters.Segments[Index];
        int32 Remaining = Segment.Length;
        const auto Append = [&](int32 PartIndex, int32 Entry, const FDungeonGridTransform& PartPose)
        {
            if (DungeonBuildAppendPart(Parts[PartIndex], Entry, PartPose, Result, Occupied, Error)) { return true; }
            Error = FText::Format(FText::FromString(TEXT("Segment {0}: {1}")), FText::AsNumber(Index + 1), Error);
            return false;
        };
        while (Remaining > 0)
        {
            const bool bLong = Remaining >= 3;
            const int32 Length = bLong ? 3 : 1;
            if (!Append(bLong ? FDungeonCorridorRules::Long : FDungeonCorridorRules::Short, 0, Pose)) { return false; }
            Pose.Origin += Pose.TransformDirection(FIntPoint(Length, 0));
            Remaining -= Length;
        }
        if (Segment.TurnAfter == EDungeonCorridorTurn::Left)
        {
            if (!Append(FDungeonCorridorRules::Corner, 0, Pose)) { return false; }
        }
        else if (Segment.TurnAfter == EDungeonCorridorTurn::Right)
        {
            const FDungeonGridTransform Corner{Pose.Origin + Pose.TransformDirection(FIntPoint(0, -Rules.Width)), (Pose.QuarterTurns + 1) % 4};
            if (!Append(FDungeonCorridorRules::Corner, 1, Corner)) { return false; }
        }
        Pose = Segment.GetTurnExit(Pose, Rules.Width);
    }
    return true;
}
