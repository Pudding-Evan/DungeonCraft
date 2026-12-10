# 布局与实例化

[English](../Layout-and-Spawning.md) · **简体中文**

在 GameMode 或关卡系统中，使用当前游戏世界的 `UWorld`、已加载的 `UDungeonDefinition` 和正整数种子。示例实现在 [`Source/DungeonCraftRuntime/Samples/DungeonSampleGameMode.cpp`](../../Source/DungeonCraftRuntime/Samples/DungeonSampleGameMode.cpp)。

## 世界子系统

```cpp
#include "Engine/World.h"
#include "Generation/DungeonWorldSubsystem.h"

bool BuildDungeon(UWorld& World, const UDungeonDefinition& Definition,
                  int32 Seed, FText& Error)
{
    auto* Dungeon = World.GetSubsystem<UDungeonWorldSubsystem>();
    if (!Dungeon)
    {
        Error = FText::FromString(TEXT("当前世界没有地牢子系统"));
        return false;
    }
    if (!Dungeon->GenerateDungeon(Definition, Seed, Error)) { return false; }
    if (Dungeon->SpawnDungeonActors(Error)) { return true; }

    Dungeon->ClearDungeon();
    return false;
}
```

| 调用 | 结果 |
| --- | --- |
| `GenerateDungeon` | 计算布局，建立世界坐标下的可走格并选定入口。求解失败时保留原地牢。求解成功后才清除旧地牢、写入新数据。只需检查布局或连通性时，可停在这一步。 |
| `SpawnDungeonActors` | 先成功生成布局，再调用此接口。每个布局实例生成一个 Actor。专用服务器跳过洞窟环境。成功后广播 `OnDungeonActorsSpawned`。对同一布局再次调用，新的实体 Actor 全部创建成功后才替换原有 Actor 并再次广播。 |
| `ClearDungeon` | 清除子系统创建的 Actor、环境和布局数据。上例在实例化失败时清理新布局，通过 `Error` 返回原因。 |

## 布局数据

`GetLayout()` 返回 `TSharedPtr<const FDungeonLayout>`。首次生成前和清理后可能为空，读取前检查 `IsValid()`。编辑器 **Dungeon → Selection** 显示的坐标和连接数来自同一份实例数据。

![平面图与选中实例的连接和坐标摘要](images/layout-instance.png)

| 字段或接口 | 用途 |
| --- | --- |
| `Instances` | 遍历 `FDungeonLayoutInstance`。`Entity` 是源实体资产，`Data` 保存本次生成的实体本地格子、开口、摆放和装饰。 |
| `GridTransform` / `GetTransform()` | 读取原点格和以 90° 为单位的旋转步数，或取得以厘米表示的世界变换。 |
| `Seed` / `Depth` / `bManualRoom` | 读取实例种子和手工房标记。对房间，`Depth` 表示从起始房间沿连接向外的深度。 |
| `GetConnections()` | 以本实例的开口索引查找对端的实例索引和开口索引，可用来建立房间连接图。 |
| `GetUnusedOpenings()` / `GetOpeningFrame(Index)` | 列出未接通的开口，或读取指定开口在布局中的中心和朝向。`CenterTwice` 保存两倍格坐标，各分量乘以 `CellSize / 2.0` 得到厘米。 |
| `FDungeonLayout::GetCounts()` / `Warnings` | 读取房间、手工房、走廊、门和环路的数量及生成提示。布局还记录地牢种子 `Seed`、搜索尝试数 `Attempts` 和成对分支数 `WingPairs`。 |

[入口与可走格](Entrance-and-Walkable-Cells.md) · [运行时集成](Runtime-Integration.md)
