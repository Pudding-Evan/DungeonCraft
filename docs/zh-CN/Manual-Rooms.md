# 手工房间

[English](../Manual-Rooms.md) · **简体中文**

在 **Entities** 选 **Manual** 房间。**Select** 编辑一件或多件摆放。地板和墙也可用[房间笔刷](Room-Brushes.md)绘制。

## 放置与选中

![选中一个摆件后的变换手柄、放置组和摆放列表](../images/room-placement.png)

| 操作 | 结果 |
| --- | --- |
| 从 **Element Library** 拖一个缩略图到视口 | 在当前放置平面创建摆放。**Select** 和 **Brush → Paint** 都可接收拖入。 |
| 单击模型，或在空白处拖出选框 | 选中一件或框内多件。手工房间按住 `Shift` 加选，`Ctrl` 单击切换该项的选中状态。 |
| Placed Elements 的摆放行 | 单击时列表和视口同步选中。双击摆放行或按 `F`，镜头对准该项。 |
| Placed Elements 的聚焦、复制、删除图标 | 分别对应 `F`、`Ctrl+D`、`Delete`。复制和删除只作用于选中的摆放。 |
| Local Transform | 在列表下方修改选中摆件相对实体原点的位置、旋转和缩放。视口中可用 `W`、`E`、`R` 切换手柄。 |
| Type Tag Override | 为这次摆放覆盖用途标签。留空时继承 Element 自身标签，其他摆放不变。 |

`Ctrl+D` 让副本沿实体本地 X 方向偏移一格。手工移动矩形笔刷生成的摆件或修改其变换、用途标签后，该摆件会独立于刷区。复制时只有副本脱离刷区。

## 分组

在右侧 **Placed Elements → Place in** 选目标组。拖入组件、单件笔刷和矩形笔刷都使用这个组。

![摆放组菜单中的组名、新建、改名和移除](images/groups.png)

| 控件或操作 | 结果 |
| --- | --- |
| Manage groups → Group Name → New Group | 建立命名组。 |
| 单击组名 / 双击组名 | 单击切换当前组，双击选中组内所有摆件。 |
| 组行铅笔 / Rename Current Group | 修改该组名称。 |
| Move to Group | 将选中的摆件移到 **Place in** 指定的组。也可把摆放行拖到目标组。 |
| Remove Current Group | 移除组名，组内物件回到 **Ungrouped**，仍留在视口中。 |

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
