# 视野与遮挡

[English](../Visibility-and-Occlusion.md) · **简体中文**

GitHub 版提供基础地图、洞窟和深度雾。Fab 版另有探索明暗、前景墙遮挡和对应的示例地图。

## 版本与位置

| 内容 | GitHub 版 | Fab 版 |
| --- | --- | --- |
| 基础地图、洞窟与深度雾 | 提供 | 提供 |
| `DungeonCraftVisibility` 模块及视野示例 | 无 | 地图 `/DungeonCraft/Visibility/Maps/DungeonVisibility`，游戏模式 `/DungeonCraft/Visibility/BP_VisibilityGameMode` |
| 探索与墙体材质 | 无 Fab 专用材质 | `/DungeonCraft/Visibility/Materials/M_DungeonExplorationBrightness`、`/DungeonCraft/Visibility/Materials/M_DungeonWallCutaway` |

## 探索与门

![同一门口关闭与打开后的可见范围](images/visibility-door.png)

左图门关闭，右图门扇已打开。关门时视线被截断，开门后视线可通过门口。角色当前可见的地面保持正常亮度，探索过但当前看不到的区域变暗。

在 **BP_VisibilityGameMode → Class Defaults → Visibility** 调整以下字段。视野仅在可渲染的单机世界（`NM_Standalone`）启用，包括单机游戏预览。网络客户端和服务器不启用。

![Fab 游戏模式的两个材质槽和三个视野参数](../images/visibility-settings.png)

| 字段 | 作用 |
| --- | --- |
| Exploration Material | 指定探索明暗的后处理材质，示例使用 `M_DungeonExplorationBrightness`。 |
| Wall Cutaway Material | 指定前景墙身的遮挡材质，示例使用 `M_DungeonWallCutaway`。 |
| Sight Radius | 角色视线半径，单位米。 |
| Edge Feather Width | 可见区边缘的过渡宽度，单位米。 |
| Explored Brightness | 已探索但不在当前视野内的亮度，范围 0–1。 |

## 墙身与墙基

![前景墙只剩墙基与完整墙身的示例](images/visibility-wall.png)

左图是前景墙遮住角色时保留的墙基，右图是房间中未遮住角色的完整墙身。角色离开遮挡位置后，墙身恢复显示。墙体在 **Elements → Element Details** 勾选 **Blocks Sight**，并在 **Wall Body Material Slots** 填写墙身槽名。基座保留单独的材质槽。在插件设置中指定 **Wall Base Preview Material** 后，可用 **Preview Wall Base** 检查，见[尺寸与拼接](Dimensions-and-Pivots.md)。

需要随开关状态挡住视线的门，应使用带 **Blocks Sight** 的 Actor 型门体，门类公开可反射的布尔属性 `DoorOpen`。插件也会查找可选的 `LeftLeaf`、`RightLeaf` 门扇网格组件。实现入口在 `Source/DungeonCraftVisibility/DungeonExploration.cpp`。地图和视野事件的接入见[实例与清理](Instances-and-Cleanup.md)。

[其他说明](Rendering.md)
