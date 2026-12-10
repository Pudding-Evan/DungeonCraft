#pragma once

#include "CoreMinimal.h"

class UDungeonDefinition;
class UDungeonEntity;

class FDungeonDefinitionEditor
{
public:
    static void SetCandidate(UDungeonDefinition& Dungeon, UDungeonEntity* Entity, bool bInclude);
    static void SetPreviewSeed(UDungeonDefinition& Dungeon, int32 Seed);
    static bool SaveDungeon(UDungeonDefinition& Dungeon, FText& Error);
};
