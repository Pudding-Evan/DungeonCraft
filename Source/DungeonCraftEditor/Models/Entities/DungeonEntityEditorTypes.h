#pragma once

#include "CoreMinimal.h"
#include "Entity/DungeonEntityRules.h"

using FDungeonDecorationList = decltype(FDungeonRoomDecorations::WallAccents);

enum class EDungeonEntityTool : uint8
{
    Select,
    RoomBrush,
    Grid,
    Openings
};

enum class EDungeonRoomBrushMode : uint8
{
    Paint,
    Rectangle
};

enum class EDungeonEntityElementSlot : uint8
{
    Floor,
    Wall1m,
    Wall2m,
    Corner,
    InnerCorner,
    Door
};

enum class EDungeonSnapMode : uint8
{
    Grid,
    Edges
};
