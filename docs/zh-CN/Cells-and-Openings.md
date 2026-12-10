# 格子与开口

[English](../Cells-and-Openings.md) · **简体中文**

## 格子类型

在 **Entities** 选手工房间或走廊部件。视口左上角点 **Cells**（`O`）。在透视或顶视中用左键点击或拖动，用选定类型覆盖格子。

![Cells 模式的四色画笔与网格叠加显示](../images/grid-tools.png)

| 控件 | 结果 |
| --- | --- |
| Walk | 可通行，运行时加入可走格。 |
| Border | 结构边界，例如外围墙占用，不能通行。 |
| Placement | 摆件占用，不能通行。 |
| Empty | 把格子标为空。`Delete` 可清光标下的一格。 |
| Filled Cells / Wireframe | 在实心色块和线框之间二选一，不改变格子类型。面板还显示各层数量、总占用格（Occupied）、范围尺寸（Bounds）及 XY 坐标范围。 |
| Cell Size cm | 一格的物理尺寸。参加同一次地牢连接的实体须使用相同格尺寸。 |

放入房间配件、门部件，或已有房间笔刷内容、开口标记、走廊部件几何时，格尺寸会锁定。在仍可改尺寸的实体上改值，会清空原坐标系下的格子覆盖。走廊的固定通道保持可走，只可改通道外的占用。

## 手工开口

在 **Openings** 选 **Add**，用 **Width (cells)** 设置开口宽度（1–64 格），在一排可走格的外缘单击，建立朝外的开口标记。选 **Remove** 再单击标记可移除，也可按住 `Ctrl` 单击。

![Openings 工具、宽度和房间边缘](../images/opening-tools.png)

![门口绿色标记与橙色移除预览的对照](images/opening-colors.png)

左图为已有开口的绿色标记。右图的橙色表示将移除已有标记。手工放置的墙不会随标记自动消失。由 **Rectangle** 绘制的墙可重刷同组同高度的区域，按新标记留口或补墙。

## 连接规则

![高级开口规则中的自身标签、允许和禁止列表](../images/opening-rules.png)

在右侧展开 **Openings → Advanced → Opening Rules** 编辑新开口的默认值。手工房间还可展开已有开口，单独改标签。**First Cell**、**Outward**、**Width In Cells** 显示起点、外向和宽度，要移动或改变格宽，在视口 **Remove** 旧标记，再按新位置和宽度 **Add**。

| 字段 | 含义 |
| --- | --- |
| Tag | 本开口的类型。 |
| Allowed Tags | 至少指定一种可接受的对端标签。两端都必须允许对方。 |
| Blocked Tags | 禁止的对端优先于允许列表。 |

默认标签共用前缀 `Craft.Opening.`。

| 实体 | 自身标签 | 默认允许 |
| --- | --- | --- |
| 房间 | Standard | Door、Passage |
| 走廊 | Passage | Standard、Door、Passage |
| 门 | Door | Standard、Passage |

除了标签匹配，两个实体须使用相同格长，两个开口须同宽、相向对齐。房间开口整段宽度紧邻外侧的每一格都要留空。房间不能直连房间，门不能直连门，修改允许标签也不例外。地牢生成后会封上未连接的房间开口。

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
