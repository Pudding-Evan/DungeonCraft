# 入口与可走格

[English](../Entrance-and-Walkable-Cells.md) · **简体中文**

`GenerateDungeon` 成功后即可取得入口和可走格，无须等待 Actor 实例化。以下 `Dungeon` 表示当前世界的 `UDungeonWorldSubsystem` 引用。

## 玩家入口

`GetEntrance()` 返回可选的世界变换。生成器在起始房间中选一格靠近房间中心的可走格，取其格心为入口位置，朝向沿用该房间的旋转。首次生成前和清理后，入口为空。

```cpp
const TOptional<FTransform>& Entrance = Dungeon.GetEntrance();
if (Entrance.IsSet())
{
    FTransform Spawn = Entrance.GetValue();
    Spawn.AddToTranslation(FVector(0, 0, CapsuleHalfHeight + 2.0f));
    RestartPlayerAtTransform(Controller, Spawn);
}
```

在 GameMode 的角色重生逻辑中使用这段代码。`Controller` 是待重生的控制器。入口在地板表面，示例从默认角色类的胶囊组件读取缩放后的半高 `CapsuleHalfHeight`，再加 2 厘米作为出生高度。其他 Pawn 按自身原点到脚底的距离调整。

## 可走格

```cpp
#include "Generation/DungeonWalkGrid.h"

auto Grid = Dungeon.GetWalkGrid();
if (!Grid) { return; }

const FIntPoint Next = Grid->GetCellAt(WorldLocation) + FIntPoint(1, 0);
if (!Grid->Contains(Next)) { return; }
const FVector Target = Grid->GetCellCenter(Next);
```

`WorldLocation` 是待查询的世界位置。示例检查 X 正方向的相邻格，若可通行，就取它的格心作为目标。格心位于地板高度，移动角色时应保留角色中心离地的高度。

| 接口 | 返回内容 |
| --- | --- |
| `GetCellAt` | 将世界位置除以格长，X 向下取整、Y 向上取整。查询两格交界处也应使用此接口。 |
| `Contains` | 指定格是否属于整座地牢的可走格集合。 |
| `GetCellCenter` / `GetCellBounds` | 取得格心的世界坐标，或该格用于三维查询的包围盒。 |
| `GetCells` / `GetCellSize` | 取得全部可走格坐标，或一格的厘米数。 |

## 示例角色

`/DungeonCraft/Samples/Character/BP_Character` 使用 [`Source/DungeonCraftRuntime/Samples/DungeonSampleCharacter.cpp`](../../Source/DungeonCraftRuntime/Samples/DungeonSampleCharacter.cpp) 中的四方向移动。**Move Mapping Context** 和 **Move Action** 分别引用 `/DungeonCraft/Samples/Input/IMC_Character` 和 `/DungeonCraft/Samples/Input/IA_Move`。每步先检查相邻格，再移向格心。**Target Yaw Turn Speed** 和 **Rotation Interp Speed** 控制转向，同目录的 [`DungeonSampleAnimInstance.cpp`](../../Source/DungeonCraftRuntime/Samples/DungeonSampleAnimInstance.cpp) 为动画提供移动状态。

[运行时集成](Runtime-Integration.md)
