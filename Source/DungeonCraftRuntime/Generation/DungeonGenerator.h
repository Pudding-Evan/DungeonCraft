#pragma once

#include "CoreMinimal.h"
#include "Generation/DungeonLayout.h"

class UDungeonDefinition;

class DCR_API FDungeonGenerator
{
public:
    static bool Generate(const UDungeonDefinition& Definition, int32 Seed, FDungeonLayout& Result, FText& Error);
};
