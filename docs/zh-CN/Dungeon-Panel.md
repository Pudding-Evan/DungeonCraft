# 地牢编辑器

[English](../Dungeon-Panel.md) · **简体中文**

**Dungeon** 编辑地牢定义并预览布局。控件位于 [`Source/DungeonCraftEditor/`](../../Source/DungeonCraftEditor)，布局与实例生成位于 [`Source/DungeonCraftRuntime/`](../../Source/DungeonCraftRuntime)。

![Dungeon 的工具栏、候选列表、实例列表、预览和详情](../images/dungeon-overview.png)

## 面板功能

| 控件或功能 | 编辑器实现 |
| --- | --- |
| **Seed**、**Random**、**Generate**、**Save**、**Plan / 3D**、**Focus** | [`Views/Dungeons/SDungeonPanel.cpp`](../../Source/DungeonCraftEditor/Views/Dungeons/SDungeonPanel.cpp) 绑定控件。[`Presenters/Dungeons/DungeonPresenter.cpp`](../../Source/DungeonCraftEditor/Presenters/Dungeons/DungeonPresenter.cpp) 管理定义、种子、生成请求和所选实例。[`Services/DungeonDefinitionEditor.cpp`](../../Source/DungeonCraftEditor/Services/DungeonDefinitionEditor.cpp) 更新并保存定义。 |
| 候选标签页、勾选、筛选和 **Edit** | [`Views/Dungeons/SDungeonEntityChecklist.cpp`](../../Source/DungeonCraftEditor/Views/Dungeons/SDungeonEntityChecklist.cpp) 构建候选列表。Presenter 将勾选结果写入地牢定义。候选数量、格尺寸和开口由运行时的 [`Generation/DungeonDefinition.cpp`](../../Source/DungeonCraftRuntime/Generation/DungeonDefinition.cpp) 校验。 |
| **Generated instances**、**Room Names**、**Opening Markers** 和三维选择 | [`Models/Dungeons/DungeonPageItems.h`](../../Source/DungeonCraftEditor/Models/Dungeons/DungeonPageItems.h) 提供实例条目。[`Views/Dungeons/SDungeonFloorPlan.cpp`](../../Source/DungeonCraftEditor/Views/Dungeons/SDungeonFloorPlan.cpp) 绘制平面图，同目录的 [`SDungeonViewport.cpp`](../../Source/DungeonCraftEditor/Views/Dungeons/SDungeonViewport.cpp) 处理三维选择和镜头聚焦。三处共享所选实例。 |
| 生成设置、洞窟雾和 **Edit Source Entity** | `Views/Dungeons/SDungeonPanel.cpp` 构建详情面板。`DungeonPresenter.cpp` 区分需要重建布局的改动和可直接更新的雾设置。**Edit Source Entity** 在 **Entities** 中打开当前实例的源实体。 |

## 预览生成

1. **Generate** 把当前 `UDungeonDefinition` 和它的 `PreviewSeed` 交给预览世界的 `UDungeonWorldSubsystem`。**Random** 为下次生成选一个新种子，现有布局保留。**Save** 将种子、候选和设置写入定义资产。
2. [`Source/DungeonCraftRuntime/Generation/DungeonGenerator.cpp`](../../Source/DungeonCraftRuntime/Generation/DungeonGenerator.cpp) 排布房间、走廊和门。运行时模块的 [`Entity/DungeonEntityOpeningMatcher.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityOpeningMatcher.cpp) 判断两端开口能否相接，[`Generation/DungeonLayout.h`](../../Source/DungeonCraftRuntime/Generation/DungeonLayout.h) 定义实例、变换、连接和生成提示。
3. [`Generation/DungeonWorldSubsystem.cpp`](../../Source/DungeonCraftRuntime/Generation/DungeonWorldSubsystem.cpp) 创建实体 Actor 和洞窟，[`Generation/DungeonValley.cpp`](../../Source/DungeonCraftRuntime/Generation/DungeonValley.cpp) 构建外围几何。**Plan** 和 **3D** 显示同一次生成的布局。

[地牢生成](Dungeon-Generation.md) · [布局与实例化](Layout-and-Spawning.md) · [编辑器架构](Editor-Architecture.md)
