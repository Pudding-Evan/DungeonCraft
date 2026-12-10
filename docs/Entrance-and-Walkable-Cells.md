# Entrance and walkable cells

**English** · [简体中文](zh-CN/Entrance-and-Walkable-Cells.md)

A successful `GenerateDungeon` makes the entrance and walk grid available before actors are spawned. In the snippets below, `Dungeon` is a reference to the current world's `UDungeonWorldSubsystem`.

## Player spawn

`GetEntrance()` returns an optional world transform. The generator chooses a walkable cell near the center of the starting room and uses that room's rotation. The optional is empty before generation and after cleanup.

```cpp
const TOptional<FTransform>& Entrance = Dungeon.GetEntrance();
if (Entrance.IsSet())
{
    FTransform Spawn = Entrance.GetValue();
    Spawn.AddToTranslation(FVector(0, 0, CapsuleHalfHeight + 2.0f));
    RestartPlayerAtTransform(Controller, Spawn);
}
```

Use this in a GameMode's player restart logic. `Controller` is the controller being restarted. For a Character, read `CapsuleHalfHeight` from the default pawn class's capsule. The sample adds its scaled half-height and 2 cm of clearance because the entrance is at floor level. For a different pawn, use the offset from its origin to the floor.

## Cell queries

```cpp
#include "Generation/DungeonWalkGrid.h"

auto Grid = Dungeon.GetWalkGrid();
if (!Grid) { return; }

const FIntPoint Next = Grid->GetCellAt(WorldLocation) + FIntPoint(1, 0);
if (!Grid->Contains(Next)) { return; }
const FVector Target = Grid->GetCellCenter(Next);
```

`WorldLocation` is the position to query. This example tests the adjacent cell along positive X and gets its center if it is walkable. When moving a character, preserve its height above that floor point.

| Method | Result |
| --- | --- |
| `GetCellAt` | Converts a world location to an integer cell. The plugin rounds X down and Y up after dividing by cell size. Use this method at shared edges. |
| `Contains` | Tests membership in the entire dungeon's set of walkable cells. |
| `GetCellCenter` / `GetCellBounds` | Returns the world-space floor center or the 3D bounds for querying a cell. |
| `GetCells` / `GetCellSize` | Returns the set of walkable cell coordinates or the side length of one cell in centimeters. |

## Sample character

`/DungeonCraft/Samples/Character/BP_Character` uses four-way movement implemented in [`Source/DungeonCraftRuntime/Samples/DungeonSampleCharacter.cpp`](../Source/DungeonCraftRuntime/Samples/DungeonSampleCharacter.cpp). **Move Mapping Context** and **Move Action** reference `/DungeonCraft/Samples/Input/IMC_Character` and `/DungeonCraft/Samples/Input/IA_Move`. Each step checks the destination cell before moving the character toward its center. **Target Yaw Turn Speed** and **Rotation Interp Speed** control turning. [`DungeonSampleAnimInstance.cpp`](../Source/DungeonCraftRuntime/Samples/DungeonSampleAnimInstance.cpp) in the same folder passes movement state to the animation.

[Runtime integration](Runtime-Integration.md)
