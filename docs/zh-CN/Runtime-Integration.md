# 运行时集成

[English](../Runtime-Integration.md) · **简体中文**

**Dungeon** 面板使用独立的预览世界。要在自己的地图生成地牢，可使用示例 GameMode，也可从当前游戏世界取得 `UDungeonWorldSubsystem`。

GitHub 版的基础地图是 `/DungeonCraft/Samples/Maps/Dungeon`。随包资产使用 UE 5.9 源码版的格式，UE 5.8 无法原样读取。探索视野地图及配套 GameMode 仅在 Fab 版提供，见[视野与遮挡](Visibility-and-Occlusion.md)。

## 示例 GameMode

在地图的 **World Settings → Game Mode → GameMode Override** 选择 `/DungeonCraft/Samples/BP_DungeonGameMode`。

![地图的 World Settings 中指定 GameMode Override](../images/map-mode.png)

要换地牢或角色，从示例 GameMode 派生蓝图，将子蓝图设为地图的 **GameMode Override**，再打开子蓝图的 **Class Defaults**。

| 设置项 | 作用 |
| --- | --- |
| **Dungeon → Dungeon Definition** | 选择要生成的地牢定义。示例使用 `/DungeonCraft/Data/dungeon/DA_Compact`。 |
| **Default Pawn Class** | 选择在入口生成的玩家角色类。 |

![GameMode 类默认值中的角色类和地牢定义](images/game-defaults.png)

`ADungeonSampleGameMode::StartPlay` 读取 `DungeonDefinition->PreviewSeed`，先生成布局，再生成 Actor。要在示例中复现某次预览，在同一份定义的 **Dungeon → Seed** 输入原种子并点 **Save**。**Generate** 可先预览，**Random** 为下次生成另选种子。定义、候选和设置保持一致时，示例启动会使用这个种子，`RestartPlayer` 会把角色放在生成的入口。实体预览有自己的[种子](Seeds.md)。

地图的 **GameMode Override** 决定启动和角色生成逻辑。地牢定义里的 **World Settings** 另行指定洞窟材质和雾体积网格。

## 自有游戏模块

在游戏模块的 `.Build.cs` 加入运行时依赖。若本模块的公开头文件使用 DungeonCraft 类型，应将依赖加入 `PublicDependencyModuleNames`。

```csharp
PrivateDependencyModuleNames.Add("DungeonCraftRuntime");
```

生成和查询接口由 C++ 提供。纯蓝图项目可复用示例 GameMode，在 **Class Defaults** 指定 **Dungeon Definition**。

| 目标 | 文档 |
| --- | --- |
| 取得世界子系统、生成布局及 Actor、读取连接 | [布局与实例化](Layout-and-Spawning.md) |
| 放置角色、换算格坐标、判断相邻格能否进入 | [入口与可走格](Entrance-and-Walkable-Cells.md) |
| 访问组件、监听生成和清理事件、更新洞窟雾 | [实例与清理](Instances-and-Cleanup.md) |

[首页](Home.md)
