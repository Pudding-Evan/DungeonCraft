#include "Entity/DungeonEntityOpening.h"

#include "DungeonCraftTags.h"
#include "Entity/DungeonEntityGrid.h"

FDungeonOpeningFrame FDungeonOpeningFrame::Transformed(const FDungeonGridTransform& Pose) const
{
    return {Pose.TransformPointTwice(CenterTwice), Pose.TransformDirection(Outward)};
}

bool FDungeonOpeningFrame::AlignTo(const FDungeonOpeningFrame& Target, FDungeonGridTransform& Result) const
{
    for (int32 Turns = 0; Turns < 4; ++Turns)
    {
        if (FDungeonGridTransform::Rotate(Outward, Turns) != Target.Outward * -1) { continue; }
        const FIntPoint Delta = Target.CenterTwice - FDungeonGridTransform::Rotate(CenterTwice, Turns);
        if (Delta.X % 2 != 0 || Delta.Y % 2 != 0) { return false; }
        Result = {FIntPoint(Delta.X / 2, Delta.Y / 2), Turns};
        return true;
    }
    return false;
}

bool FDungeonEntityOpening::IsValid() const
{
    return HasValidGeometry() && Tag.IsValid() && !AllowedTags.IsEmpty();
}

bool FDungeonEntityOpening::HasValidGeometry() const
{
    const bool bAlongX = (Outward.X == -1 || Outward.X == 1) && Outward.Y == 0;
    const bool bAlongY = (Outward.Y == -1 || Outward.Y == 1) && Outward.X == 0;
    return (bAlongX || bAlongY) && WidthInCells >= 1 && WidthInCells <= 64
        && FDungeonCellSet::IsInBounds(FirstCell) && FDungeonCellSet::IsInBounds(GetInsideCell(WidthInCells - 1));
}

bool FDungeonEntityOpening::Accepts(const FDungeonEntityOpening& Other) const
{
    return Other.Tag.IsValid() && Other.Tag.MatchesAny(AllowedTags) && !Other.Tag.MatchesAny(BlockedTags);
}

FIntPoint FDungeonEntityOpening::GetSpan() const
{
    return FIntPoint(FMath::Abs(Outward.Y), FMath::Abs(Outward.X));
}

FIntPoint FDungeonEntityOpening::GetCenterTwice() const
{
    // Doubled grid coordinates represent edge midpoints without floating-point storage.
    return FDungeonEntityGrid::EdgeCenterTwice(FirstCell, FirstCell + Outward) + GetSpan() * (WidthInCells - 1);
}

FDungeonEntityOpening FDungeonEntityOpening::Transformed(const FDungeonGridTransform& Transform) const
{
    FDungeonEntityOpening Result = *this;
    const FIntPoint First = Transform.TransformCell(FirstCell);
    const FIntPoint Last = Transform.TransformCell(GetInsideCell(WidthInCells - 1));
    Result.FirstCell = FIntPoint(FMath::Min(First.X, Last.X), FMath::Min(First.Y, Last.Y));
    Result.Outward = Transform.TransformDirection(Outward);
    return Result;
}

FDungeonOpeningRules::FDungeonOpeningRules()
{
    Tag = DungeonCraftTag_OpeningStandard;
    AllowedTags.AddTag(DungeonCraftTag_OpeningStandard);
}

FDungeonOpeningRules FDungeonOpeningRules::ForEntityFamily(FGameplayTag Family)
{
    FDungeonOpeningRules Rules;
    if (Family == DungeonCraftTag_EntityRoom)
    {
        Rules.AllowedTags.Reset();
        Rules.AllowedTags.AddTag(DungeonCraftTag_OpeningDoor);
        Rules.AllowedTags.AddTag(DungeonCraftTag_OpeningPassage);
    }
    else if (Family == DungeonCraftTag_EntityCorridor)
    {
        Rules.Tag = DungeonCraftTag_OpeningPassage;
        Rules.AllowedTags.AddTag(DungeonCraftTag_OpeningDoor);
        Rules.AllowedTags.AddTag(DungeonCraftTag_OpeningPassage);
    }
    else if (Family == DungeonCraftTag_EntityDoor)
    {
        Rules.Tag = DungeonCraftTag_OpeningDoor;
        Rules.AllowedTags.AddTag(DungeonCraftTag_OpeningPassage);
    }
    return Rules;
}

bool FDungeonOpeningRules::IsValid() const
{
    return Tag.IsValid() && !AllowedTags.IsEmpty();
}

FDungeonEntityOpening FDungeonOpeningRules::MakeOpening(FIntPoint FirstCell, FIntPoint Outward, int32 Width) const
{
    FDungeonEntityOpening Opening;
    Opening.FirstCell = FirstCell;
    Opening.Outward = Outward;
    Opening.WidthInCells = Width;
    Opening.Tag = Tag;
    Opening.AllowedTags = AllowedTags;
    Opening.BlockedTags = BlockedTags;
    return Opening;
}
