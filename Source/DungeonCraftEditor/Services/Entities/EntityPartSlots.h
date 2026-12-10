#pragma once

#include "AssetRegistry/AssetData.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"

class UDungeonEntity;
class UDungeonElement;
class UWorld;
struct FDungeonElementPlacement;
struct FDungeonRoomParts;
struct FDungeonElementListItem;

class FEntityPartSlots
{
public:
    static FDungeonElementPlacement* GetRoomPart(FDungeonRoomParts& Parts, EDungeonEntityElementSlot Slot);
    static bool MatchesRuleElement(const FDungeonElementListItem& Item, EDungeonEntityElementSlot Slot);
    static bool FindRoomSlot(const FAssetData& Asset, EDungeonEntityElementSlot& Slot, FText& Error);
    static bool SetRuleElement(UDungeonEntity& Entity, UWorld* World, EDungeonEntityElementSlot Slot, const FAssetData& Asset,
        FText& Error, bool bToggleRoomFloor);
};
