# 生成参数

[English](../Generation-Settings.md) · **简体中文**

在 **Dungeon** 左侧勾选候选，右侧设置房间数量和连接条件。改完后用同一 **Seed** 点 **Generate**，可对照参数对布局的影响。

![Dungeon 右侧的房间、布局、走廊、门和高级搜索设置](../images/generation-fields.png)

## 房间

**Rooms** 中的数量只统计房间，走廊和门另计。

| 设置项 | 作用 |
| --- | --- |
| Min Rooms | 每座地牢至少生成多少间房，范围 2–64。 |
| Max Rooms | 房间总数上限，范围为 **Min Rooms** 到 64。 |
| Min Manual Rooms | 手工房间数下限，范围为 0 到 **Min Rooms**。 |
| Max Manual Rooms | 手工房间数上限，介于 **Min Manual Rooms** 和 **Max Rooms** 之间。手工候选数须达到该上限，实际数量按本次房间总数分配。 |
| Max Connections per Room | 单间房的连接数上限，范围 2–8。实际连接数还受该房开口数限制。 |

## 布局

在 **Layout** 调整分支和环路。

| 设置项 | 作用 |
| --- | --- |
| Branching | 取值 0–1。越高越倾向从靠近入口的房间分叉，越低越倾向延长已有路径。 |
| Local Symmetry | 取值 0–1。越高越倾向沿入口轴线扩展，或在两侧成对放置房间。仍需有匹配的开口和足够的空间。 |
| Loop Count | 额外连接形成的目标环路数，范围 0–16。底部提示会报告实际接通的环路数。 |

## 走廊与门

在 **Corridors** 设置连接路径的长度和转弯次数。

| 设置项 | 作用 |
| --- | --- |
| Min Corridor Length | 路径中所有直段的长度总和至少为多少格，下限为 1 格。 |
| Max Corridor Length | 路径中所有直段的长度总和最多为多少格，上限为 64 格。 |
| Max Corridor Turns | 每条路径最多转几次弯，取 0、1 或 2。 |

**Doors → Door Chance** 控制房间开口安装门的概率，范围 0–1。门和走廊直连都可用时才会按该概率选择。

## 搜索

在 **Search** 展开高级属性。提高上限可尝试更多方案，也可能延长生成时间。

| 设置项 | 作用 |
| --- | --- |
| Candidate Budget | 每次扩展布局时最多尝试多少个摆放方案，范围 16–512。寻找环路时，最多检查该数值两倍的开口组合。 |
| Retry Count | 最多尝试几次布局搜索，范围 1–16。 |

[地牢生成](Dungeon-Generation.md)
