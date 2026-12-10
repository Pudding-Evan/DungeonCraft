# 程序化房间

[English](../Procedural-Rooms.md) · **简体中文**

在 **Entities** 选 **Procedural** 房间。右侧 **Room Pieces** 定义用哪些部件建造，**Generation** 定义可走区域形状，**Openings** 决定可用开口的数量和宽度。

![程序化房间的俯视轮廓、部件区和参数区](../images/proc-overview.png)

实体会按当前设置与预览种子重建。

## 部件

**Floors** 可选多种地板。**Wall 1m**、**Wall 2m** 分别选两种长度的直墙。**Outer Corner** 处理凸角，**Inner Corner** 处理凹角。点缩略图可打开按标签和墙形筛选的选择框，选定时会继续校验尺寸。尺寸和轴心见[尺寸与拼接](Dimensions-and-Pivots.md)。

## 形状与尺寸

![Generation 和 Openings 的实机属性](../images/proc-fields.png)

| 字段 | 作用 |
| --- | --- |
| Room Shape | **Rectangle** 为单个矩形。**Rectangle Union** 将多个相交矩形合成连通的折角轮廓。 |
| Minimum Width / Depth (cells) | 包住全部可走格的最小矩形可取的宽、深下限，均按格计，外围墙不计入。 |
| Maximum Width / Depth (cells) | 最大宽、深。最大宽 × 最大深不能超过 1024 格。 |
| Min Rectangles | 组合形状使用的最少矩形数，范围 2–32。 |
| Max Rectangles | 组合形状使用的最多矩形数，不能小于 **Min Rectangles**，上限为 32。 |
| Minimum Rectangle Side (cells) | 每块矩形的最短边，至少 3 格。只对组合形状生效。 |

房间的尺寸范围须能容纳完整的 1 米墙模块。组合形状必须使用 100 厘米格。最小宽、深均须至少为「最短边＋最多矩形数−1」。例如最短边 3、最多 4 个矩形时，最小宽、深都至少 6 格。

## 开口与预览

| 字段 | 作用 |
| --- | --- |
| Min Openings | 生成时要求的最少开口数，范围 0–64。 |
| Max Openings | 允许的最多开口数，范围为 **Min Openings** 至 64。每个开口及其间隔都须有足够的墙长。 |
| Opening Width (cells) | 每个开口的宽度，范围 1–64 格。开口须跨完整的 1 米墙模块，距角部及相邻开口均至少留 1 米墙。 |
| Advanced → Opening Rules | 为生成的开口指定标签和连接规则。 |
| Preview → Seed / New Seed / Preview Seed | 固定、换用或复看实体种子，详见[种子](Seeds.md)。 |

两个数量都设为 0 可预览封闭房间。地牢候选房间至少要有一个可连接的开口。

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
