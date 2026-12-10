# 组件管理

[English](../Element-Library.md) · **简体中文**

在 **Entities → Element Library** 管理可复用的 Element。入口见[资产](Assets.md)。

## 浏览与筛选

![Elements 浮窗的工具栏、筛选、缩略图和详情](../images/library.png)

| 控件 | 操作结果 |
| --- | --- |
| New Element | 打开新建窗口。 |
| Save | 保存左侧选中的组件。 |
| Delete | 删除左侧选中的组件，可用 `Ctrl` 或 `Shift` 多选。 |
| Refresh | 重新扫描 **Element Folder**，更新列表。 |
| Search names or tags | 按显示名或标签搜索。输入多个词时，每个词都要匹配。 |
| Select Tags | 勾多个标签时，匹配任一所选标签即可列出。点标签旁的 × 移除该条件，**Clear Filters** 清空筛选。 |
| 组件缩略图 | 单击缩略图打开右侧 **Element Details**。把缩略图拖入手工房间或走廊部件的视口，可放置一个组件。 |
| Element Details → Focus / × | **Focus** 将预览镜头对准模型，右上角 × 收起详情。 |

## 添加

点 **New Element**。在 **Element Type** 选择资源类型，再填写名称、资源和标签。

![New Element 中的类型、名称、资源字段和创建按钮](../images/create-actor-guide.png)

| 控件 | 填写内容 |
| --- | --- |
| Element Type | **Static Mesh** 引用静态网格，**Skeletal Mesh** 引用骨骼网格，**Actor** 引用 Actor 类。 |
| Element Name / Save to | 输入单行、库内唯一的名称。**Save to** 显示将创建的 `DA_` 资产路径。新建名称不能含目录分隔符。 |
| Mesh / Skeletal Mesh / Actor Class | 根据类型选资源。图中类型已选 **Actor**，**Actor Class** 仍为 **None**。点 **None** 可选择项目中可实例化的原生 Actor 类或蓝图类。 |
| Tags | 在标签下拉框勾选用途。各标签的含义见[组件类型与标签](Element-Types-and-Tags.md)。切换类型后需重新指定对应资源。 |
| Create and Save | 创建并保存数据资产，成功后在库中选中。 |
| Cancel | 关闭窗口并放弃草稿。 |

## 修改与命名

![Element Details 中的显示名、模型预览和属性](../images/rename-element.png)

① 单击左侧缩略图。② 在右侧名称框输入新显示名并按回车。③ 在 **Element** 分组修改网格、标签或专用属性，再点工具栏 **Save**。

名称忽略大小写检查重复。建议用“用途＋规格”命名，如 `Wall_Panel_1m`。新建时生成 `DA_Wall_Panel_1m`。之后在此改名只更新库内显示名，已有资产的包名不变。组件库没有双击缩略图改名的操作。

## 删除

在左侧选中一个或多个 Element，点 **Delete**。在 UE 资产删除对话框检查引用关系，确认后删除组件数据资产。源网格、骨骼网格或 Actor 类仍保留。只想从某一间房拿掉一个摆件时，用[手工房间](Manual-Rooms.md)里的 **Placed Elements**。

## 内容浏览器

插件数据默认在内容浏览器中隐藏。在 **All Filters → Other Filters** 选择 **Show DungeonCraft Data**，然后在过滤器栏点该项，可显示或隐藏组件、实体和地牢定义。双击已显示的数据资产可打开对应的 DungeonCraft 面板。

![内容浏览器中的 Show DungeonCraft Data 过滤项](../images/browser-filter.png)

内容浏览器不能修改这三类数据资产的文件名。组件显示名在 **Elements** 右侧修改，实体用 **Entities → Actions → Rename**。

[资产](Assets.md)
