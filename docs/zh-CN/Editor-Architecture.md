# 编辑器架构

[English](../Editor-Architecture.md) · **简体中文**

主工具栏的 **DungeonCraft** 打开 **Entities** 和 **Dungeon** 两个页签。**Entities** 左下角的 **Element Library** 单独打开或关闭 **Elements** 浮窗。

## 模块

| 目录 | 职责 |
| --- | --- |
| [`Source/DungeonCraftEditor/`](../../Source/DungeonCraftEditor) | 编辑器界面和资产编辑。[`DungeonCraftEditorModule.cpp`](../../Source/DungeonCraftEditor/DungeonCraftEditorModule.cpp) 注册工具栏按钮、编辑器页签和 **Tools** 下的示例地图。[`Widgets/SDungeonCraftEditor.cpp`](../../Source/DungeonCraftEditor/Widgets/SDungeonCraftEditor.cpp) 创建两个页签，[`Views/Entities/SDungeonEntityPanel.cpp`](../../Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp) 管理组件库浮窗。 |
| [`Source/DungeonCraftRuntime/`](../../Source/DungeonCraftRuntime) | 定义 Element、Entity 和地牢数据，构建实体、求解布局，并由世界子系统生成场景 Actor。编辑器预览和游戏共用这些实现。 |

GitHub 版包含以上两个模块。探索视野和前景墙遮挡由 Fab 版另附的 `DungeonCraftVisibility` 提供，见[视野与遮挡](Visibility-and-Occlusion.md)。

## MVP 分工

以下目录相对 `Source/DungeonCraftEditor/`。

| 层 | 目录 | 职责 |
| --- | --- | --- |
| View | [`Views/`](../../Source/DungeonCraftEditor/Views) | 创建 Slate 控件，接收鼠标和键盘输入，绘制视口。修改按钮文字、位置或手势从这里找。 |
| Presenter | [`Presenters/`](../../Source/DungeonCraftEditor/Presenters) | 处理界面命令，维护选择、筛选和预览状态，调用服务修改或保存资产。 |
| Model | [`Models/`](../../Source/DungeonCraftEditor/Models) | 定义列表条目、树节点和筛选条件。写入磁盘的数据资产类型位于运行时模块。 |
| 编辑服务 | [`Services/`](../../Source/DungeonCraftEditor/Services) | 读写资产、记录可撤销的编辑，更新配件、摆放和格子。 |
| 共享界面 | [`Shared/Widgets/`](../../Source/DungeonCraftEditor/Shared/Widgets)、[`Shared/Preview/`](../../Source/DungeonCraftEditor/Shared/Preview) | 提供标签选择器、缩略图、预览场景和灯光。 |

## 面板入口

| 面板 | View | Presenter | 编辑服务 |
| --- | --- | --- | --- |
| [组件库（Elements）](Elements-Panel.md) | [`Views/Elements/`](../../Source/DungeonCraftEditor/Views/Elements) | [`Presenters/Elements/`](../../Source/DungeonCraftEditor/Presenters/Elements) | [`Services/ElementAssetEditor.cpp`](../../Source/DungeonCraftEditor/Services/ElementAssetEditor.cpp) |
| [实体编辑器（Entities）](Entities-Panel.md) | [`Views/Entities/`](../../Source/DungeonCraftEditor/Views/Entities) | [`Presenters/Entities/`](../../Source/DungeonCraftEditor/Presenters/Entities) | [`Services/Entities/`](../../Source/DungeonCraftEditor/Services/Entities) |
| [地牢编辑器（Dungeon）](Dungeon-Panel.md) | [`Views/Dungeons/`](../../Source/DungeonCraftEditor/Views/Dungeons) | [`Presenters/Dungeons/`](../../Source/DungeonCraftEditor/Presenters/Dungeons) | [`Services/DungeonDefinitionEditor.cpp`](../../Source/DungeonCraftEditor/Services/DungeonDefinitionEditor.cpp) |

项目设置声明在 [`Settings/DungeonCraftEditorSettings.h`](../../Source/DungeonCraftEditor/Settings/DungeonCraftEditorSettings.h)，默认值在插件根目录的 [`Config/DefaultDungeonCraft.ini`](../../Config/DefaultDungeonCraft.ini)。内容浏览器中过滤和打开数据资产的实现在 [`Assets/DungeonCraftAsset.cpp`](../../Source/DungeonCraftEditor/Assets/DungeonCraftAsset.cpp)。

[运行时集成](Runtime-Integration.md) · [首页](Home.md)
