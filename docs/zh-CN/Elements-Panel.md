# 组件库

[English](../Elements-Panel.md) · **简体中文**

在 **Entities → Element Library** 打开 **Elements**，可以创建、查找和编辑可复用的组件。面板操作见[组件管理](Element-Library.md)。下表路径相对 [`Source/DungeonCraftEditor/`](../../Source/DungeonCraftEditor)。

![Elements 的工具栏、资产列表和详情面板](../images/library.png)

## 组件编辑

| 界面功能 | 实现位置 |
| --- | --- |
| **New Element**、**Element Type**、**Create and Save** | [`Views/Elements/SDungeonElementCreateDialog.cpp`](../../Source/DungeonCraftEditor/Views/Elements/SDungeonElementCreateDialog.cpp) 创建窗口。[`Presenters/Elements/ElementCreatePresenter.cpp`](../../Source/DungeonCraftEditor/Presenters/Elements/ElementCreatePresenter.cpp) 在切换类型时替换草稿。[`Services/ElementAssetEditor.cpp`](../../Source/DungeonCraftEditor/Services/ElementAssetEditor.cpp) 检查名称，计算包路径并创建资产。 |
| 选择缩略图、修改详情、**Save**、**Delete**、**Refresh** | [`Views/Elements/SDungeonElementPanel.cpp`](../../Source/DungeonCraftEditor/Views/Elements/SDungeonElementPanel.cpp) 构建组件库。[`Presenters/Elements/ElementLibraryPresenter.cpp`](../../Source/DungeonCraftEditor/Presenters/Elements/ElementLibraryPresenter.cpp) 记录当前选择并调用资产编辑服务。[`Services/DungeonCraftAssetSubsystem.cpp`](../../Source/DungeonCraftEditor/Services/DungeonCraftAssetSubsystem.cpp) 将资产变化通知其他面板。 |
| 名称和标签筛选 | [`Shared/Widgets/SDungeonAssetBrowser.h`](../../Source/DungeonCraftEditor/Shared/Widgets/SDungeonAssetBrowser.h) 和同目录的 [`SDungeonTagFilter.cpp`](../../Source/DungeonCraftEditor/Shared/Widgets/SDungeonTagFilter.cpp) 创建筛选控件。[`Models/DungeonAssetFilter.h`](../../Source/DungeonCraftEditor/Models/DungeonAssetFilter.h) 匹配名称和标签，[`Models/Elements/ElementListItem.h`](../../Source/DungeonCraftEditor/Models/Elements/ElementListItem.h) 提供条目。 |
| 缩略图与拖放 | [`Shared/Widgets/SDungeonElementThumbnail.cpp`](../../Source/DungeonCraftEditor/Shared/Widgets/SDungeonElementThumbnail.cpp) 和同目录的 [`DungeonAssetView.cpp`](../../Source/DungeonCraftEditor/Shared/Widgets/DungeonAssetView.cpp) 处理缩略图与交互。[`Services/DungeonAssetMetadata.h`](../../Source/DungeonCraftEditor/Services/DungeonAssetMetadata.h) 读取名称和类型，[`Shared/Widgets/DungeonElementTagStyle.cpp`](../../Source/DungeonCraftEditor/Shared/Widgets/DungeonElementTagStyle.cpp) 定义标签样式。 |
| 模型预览、**Focus**、**Preview Wall Base** | [`Views/Elements/SDungeonElementViewport.cpp`](../../Source/DungeonCraftEditor/Views/Elements/SDungeonElementViewport.cpp) 控制视口。[`Shared/Preview/DungeonElementPreview.cpp`](../../Source/DungeonCraftEditor/Shared/Preview/DungeonElementPreview.cpp) 生成预览对象，同目录的 [`DungeonPreviewScene.cpp`](../../Source/DungeonCraftEditor/Shared/Preview/DungeonPreviewScene.cpp) 设置天空和灯光。 |

## 组件数据

[`Source/DungeonCraftRuntime/Element/DungeonElement.h`](../../Source/DungeonCraftRuntime/Element/DungeonElement.h) 声明静态网格、骨骼网格和 Actor 三类 Element，以及各类属性和显示条件。同目录的 [`DungeonElement.cpp`](../../Source/DungeonCraftRuntime/Element/DungeonElement.cpp) 测量本地包围盒，校验资源与属性。组件库与配件选择器使用的内置标签在 [`Source/DungeonCraftRuntime/DungeonCraftTags.cpp`](../../Source/DungeonCraftRuntime/DungeonCraftTags.cpp)。

[编辑器架构](Editor-Architecture.md)
