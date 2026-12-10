# 实例与清理

[English](../Instances-and-Cleanup.md) · **简体中文**

## 场景实例

`SpawnDungeonActors` 成功后，`GetDungeonActors()` 返回本轮 `ADungeonEntityActor` 的弱引用。使用前检查 `Get()` 或 `IsValid()`。重新生成后要重新取引用。

| 接口 | 用途 |
| --- | --- |
| `GetSourceEntity()` | 取得这个场景实例对应的 Entity 资产。 |
| `GetInstanceData()` | 读取实例的 `Grid`、`Openings`、`Placements`、`Decorations` 和 `VegetationSeed`。其中格坐标为实体本地坐标。 |
| `GetPlacementComponent(Index)` | 用有效的摆放索引取得场景组件。静态网格、骨骼网格和 Actor 型 Element 分别创建静态网格组件、骨骼网格组件和子 Actor 组件。 |
| `ForEachWallDecoration` / `GetVegetationCount` | 遍历墙面装饰组件，或读取当前已经生成的植被实例数。PCG 植被使用实例化静态网格显示。 |

在关卡中选中生成的 Actor，展开 **Details → Instance Data → Placements** 或 **Decorations** 可检查实例数据。要修改源实体中某个摆件的 **Local Transform**，到 **Entities** 编辑。

只生成单个实体时，以 `FDungeonEntityBuilder::Build` 取得 `FDungeonEntityInstanceData`，然后把源资产、这份实例数据和错误输出参数传给 `ADungeonEntityActor::BuildInstance`。

## 事件与清理

| 时机 | 操作 |
| --- | --- |
| 生成前 | 要跟踪多轮地牢的小地图或交互系统，应先订阅 `OnDungeonActorsSpawned` 和 `OnDungeonClearing`。 |
| `OnDungeonActorsSpawned` | 重新获取布局、可走格和场景 Actor，建立小地图或登记交互。对同一布局再次成功实例化也会广播。 |
| `OnDungeonClearing` | 在 Actor 销毁前停止更新，释放旧索引、弱引用和布局缓存。即使之前没有地牢，调用清理也会广播。 |
| 换层或退出地牢 | 调用 `ClearDungeon()` 销毁实体和洞窟，恢复临时隐藏的高度雾，并清空入口、可走格和布局。 |
| 世界关闭 | 子系统在 `Deinitialize` 自动清理。监听者在结束使用时解除自己的委托绑定。 |

## 洞窟雾

`UpdateCavernFog(Settings, Error)` 校验雾密度、翻倍深度、颜色和补光。已有雾材质时会立即更新。`MatchesCavernWall(Settings)` 将墙高、墙深与本轮生成使用的值比较。要更改洞壁几何，需要重新生成。对应编辑器设置见[洞窟与雾气](Caverns-and-Fog.md)。

[运行时集成](Runtime-Integration.md)
