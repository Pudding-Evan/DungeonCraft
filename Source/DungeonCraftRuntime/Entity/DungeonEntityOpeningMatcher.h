#pragma once

#include "CoreMinimal.h"

struct FDungeonEntityInstanceData;

// Checks compatibility only. It does not place or connect dungeon entities.
class DCR_API FDungeonEntityOpeningMatcher
{
public:
    static bool CanMatch(const FDungeonEntityInstanceData& A, int32 OpeningA,
        const FDungeonEntityInstanceData& B, int32 OpeningB, FText& Error);
};
