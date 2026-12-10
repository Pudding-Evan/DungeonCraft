#include "Entity/DungeonEntityOpeningMatcher.h"

#include "Entity/DungeonEntityInstanceData.h"

bool FDungeonEntityOpeningMatcher::CanMatch(const FDungeonEntityInstanceData& A, int32 OpeningA,
    const FDungeonEntityInstanceData& B, int32 OpeningB, FText& Error)
{
    Error = FText::GetEmpty();
    if (!A.Openings.IsValidIndex(OpeningA) || !B.Openings.IsValidIndex(OpeningB))
    {
        Error = FText::FromString(TEXT("Choose an opening on each entity."));
        return false;
    }
    const FGameplayTag LeftFamily = A.GetFamilyTag();
    const FGameplayTag RightFamily = B.GetFamilyTag();
    if (!LeftFamily.IsValid() || !RightFamily.IsValid()
        || (LeftFamily == RightFamily && LeftFamily != DungeonCraftTag_EntityCorridor))
    {
        Error = FText::FromString(TEXT("These entity types cannot connect. Room-to-room and door-to-door connections are not allowed."));
        return false;
    }
    const FDungeonEntityOpening& Left = A.Openings[OpeningA];
    const FDungeonEntityOpening& Right = B.Openings[OpeningB];
    if (!Left.IsValid() || !Right.IsValid())
    {
        Error = FText::FromString(TEXT("An opening needs valid grid coordinates, direction, width, Tag and Allowed Tags."));
        return false;
    }
    if (A.CellSize < 1 || A.CellSize > 10000 || A.CellSize != B.CellSize || Left.WidthInCells != Right.WidthInCells)
    {
        Error = FText::FromString(TEXT("Opening widths and entity cell sizes must match."));
        return false;
    }
    if (!Left.Accepts(Right) || !Right.Accepts(Left))
    {
        Error = FText::FromString(TEXT("Both openings must allow their peer's Tag. Blocked Tags take priority."));
        return false;
    }
    return true;
}
