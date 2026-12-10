# 走廊

[English](../Corridors.md) · **简体中文**

在 **Entities** 选 Corridor 类型的实体。右侧三个部件按钮编辑原型，**Preview** 返回整条路线。

![走廊部件按钮及 Corner 编辑时的通道](images/corridor-parts.png)

## 直段与转角

| 控件 | 结果 |
| --- | --- |
| 1 Cell | 编辑一格长的直段，生成时补足余下的长度。 |
| 3 Cells | 编辑三格长的直段，较长路段优先复用它。 |
| Corner | 编辑一次左转的部件。右转会反向复用同一部件。 |
| 视口中的 Select / Brush / Cells | 选中并摆放组件、刷单件或改通道外的格子。三个部件各自保存摆放、分组和格子覆盖。 |
| Preview | 结束单个部件编辑，查看 **Segments** 拼成的整条路径。 |

每个部件都要有地板。**Width** 为所有部件共用的通行宽度，可选 1 或 2 格。任一部件已有摆放或自定义格后，宽度锁定。

## 路径预览

![Segments 展开的长度、转向、宽度和种子](../images/corridor-segments.png)

| 控件 | 操作结果 |
| --- | --- |
| Segments | 添加或移除预览路径中的直段，至少保留一段。数组顺序就是行进顺序。 |
| Length | 该段直行格数至少为 1，所有直段的长度总和最多 64 格。 |
| Turn After | 中间段选 **Left** 或 **Right** 连接转角，最后一段选 **None**。 |
| Width | 当前通道的格宽，两种直段和转角共用。 |
| Preview Seed | 在整段预览且开启自动装饰时出现。点它用当前种子重建整段和地板装饰。 |

整段两端各有一个同宽开口。**Segments** 只描述此处的预览路径。整座地牢会按[生成参数](Generation-Settings.md)决定实际走廊的长度和转弯。

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
