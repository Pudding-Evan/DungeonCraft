# 门

[English](../Doors.md) · **简体中文**

在 **Entities** 选 Door 类型的实体，在右侧指定 **Door**、**Floor** 和 **Width**。

![门实体的门体与地板槽、宽度和两端开口](images/door-guide.png)

| 控件 | 结果 |
| --- | --- |
| Door | 选择带 `Craft.Element.Door` 的 Element。可用静态模型，也可用带开门逻辑的 Actor 类。 |
| Floor | 选择带 `Craft.Element.Floor` 的 Element，铺在门下。点已选槽可更换，**Clear selection** 清除。 |
| Width | 选 1 或 2 格。门体与通行宽度匹配，沿行进方向的地板深 1 格。 |
| 视口中的前后开口 | 门在两端建立朝向相反的同宽开口。连接标签由 **Openings → Advanced → Opening Rules** 决定。 |

宽度按门体的实际水平包围盒检查，具体范围见[尺寸与拼接](Dimensions-and-Pivots.md)。连接时，门的格宽须与房间或走廊的开口一致。房间入口有多大概率安装门，另在 **Dungeon → Doors → Door Chance** 设置。

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
