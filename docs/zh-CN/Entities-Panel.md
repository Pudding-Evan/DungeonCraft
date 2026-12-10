# 实体编辑器

[English](../Entities-Panel.md) · **简体中文**

**Entities** 用于编辑房间、走廊和门。界面入口是 [`Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp)。同一模块中的 [`Presenters/Entities/EntityPresenter.cpp`](../../Source/DungeonCraftEditor/Presenters/Entities/EntityPresenter.cpp) 管理当前实体及其可用工具。

![实体视口、变换手柄、放置组和 Placed Elements 列表](../images/room-placement.png)

## 资产与详情

下表路径相对 [`Source/DungeonCraftEditor/`](../../Source/DungeonCraftEditor)。

| 界面功能 | 实现位置 |
| --- | --- |
| 名称、**New**、**Actions**、**Save** | `Views/Entities/SDungeonEntityPanel.cpp` 创建控件，[`Services/Entities/EntityAssetEditor.cpp`](../../Source/DungeonCraftEditor/Services/Entities/EntityAssetEditor.cpp) 创建、重命名和保存实体资产。 |
| **Element Library**、拖入组件、配件选择 | [`Presenters/Entities/ElementPalettePresenter.cpp`](../../Source/DungeonCraftEditor/Presenters/Entities/ElementPalettePresenter.cpp) 记录当前组件，[`Views/Entities/SDungeonElementPicker.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonElementPicker.cpp) 创建选择器。[`Services/Entities/EntityPartSlots.cpp`](../../Source/DungeonCraftEditor/Services/Entities/EntityPartSlots.cpp) 在装入配件槽前检查类别与尺寸。 |
| 房间、走廊、门、装饰和预览种子 | [`Views/Entities/SDungeonEntitySettings.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonEntitySettings.cpp) 创建设置控件，[`Services/Entities/EntityEdit.cpp`](../../Source/DungeonCraftEditor/Services/Entities/EntityEdit.cpp) 应用修改。规则字段定义在运行时模块的 [`Entity/DungeonEntityRules.h`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityRules.h)。 |
| 分组、摆放列表、**Local Transform** | [`Views/Entities/SDungeonPlacementTree.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonPlacementTree.cpp) 和同目录的 [`SDungeonPlacementDetails.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonPlacementDetails.cpp) 显示列表与详情。[`Models/Entities/EntityPageItems.h`](../../Source/DungeonCraftEditor/Models/Entities/EntityPageItems.h) 定义树节点，`Services/Entities/EntityEdit.cpp` 修改摆放。 |

## 视口工具

视口文件位于 [`Source/DungeonCraftEditor/Views/Entities/Viewport/`](../../Source/DungeonCraftEditor/Views/Entities/Viewport)，下表的 [`Services/`](../../Source/DungeonCraftEditor/Services) 路径相对编辑器模块。

| 工具 | 实现位置 |
| --- | --- |
| 工具栏、方向球、镜头 | [`SDungeonEntityViewport.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityViewport.cpp)、[`SDungeonEntityViewportToolbar.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityViewportToolbar.cpp) 和 [`SDungeonViewDirectionControl.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonViewDirectionControl.cpp) 创建控件。[`DungeonEntityViewportClient.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/DungeonEntityViewportClient.cpp) 分派输入，[`EntityViewportPreview.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityViewportPreview.cpp) 更新预览场景。 |
| **Select**、框选、吸附 | [`EntitySelectionTool.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntitySelectionTool.cpp) 处理选择，[`EntityViewportSnapping.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityViewportSnapping.cpp) 和 [`Services/Entities/DungeonEdgeSnap.cpp`](../../Source/DungeonCraftEditor/Services/Entities/DungeonEdgeSnap.cpp) 处理吸附。[`Services/Entities/EntityEditGesture.cpp`](../../Source/DungeonCraftEditor/Services/Entities/EntityEditGesture.cpp) 将一次编辑手势记为一步撤销。 |
| **Brush → Paint / Rectangle** | [`EntityElementBrushTool.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityElementBrushTool.cpp) 放置单件，[`EntityRoomBrushTool.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityRoomBrushTool.cpp) 处理矩形笔画。[`Services/Entities/RoomBrush.cpp`](../../Source/DungeonCraftEditor/Services/Entities/RoomBrush.cpp) 重建刷区地板和外围墙。 |
| **Cells / Openings** | [`SDungeonEntityGridPanel.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityGridPanel.cpp) 创建格子控件，[`EntityGridBrushTool.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityGridBrushTool.cpp) 绘制格子，[`EntityOpeningTool.cpp`](../../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityOpeningTool.cpp) 添加或移除开口。格子与开口的数据实现在运行时模块的 [`Entity/DungeonEntityGrid.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityGrid.cpp) 和 [`Entity/DungeonEntityOpening.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityOpening.cpp)。 |

## 实体构建

编辑器预览和游戏共用 [`Source/DungeonCraftRuntime/Entity/`](../../Source/DungeonCraftRuntime/Entity) 下的实现。[`DungeonEntityBuilder.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilder.cpp) 装配实体，[`DungeonEntityBuilderRoom.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderRoom.cpp) 计算房间轮廓，[`DungeonEntityBuilderOpenings.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderOpenings.cpp) 处理开口。[`DungeonEntityBuilderDecor.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderDecor.cpp) 和 [`DungeonVegetationSampler.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonVegetationSampler.cpp) 生成装饰与植被采样点。结果保存在 `FDungeonEntityInstanceData` 中，[`DungeonEntityActor.cpp`](../../Source/DungeonCraftRuntime/Entity/DungeonEntityActor.cpp) 根据这份数据创建场景组件。

[房间、走廊与门](Rooms-Corridors-and-Doors.md) · [编辑器架构](Editor-Architecture.md)
