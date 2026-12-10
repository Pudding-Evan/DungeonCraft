# 种子

[English](../Seeds.md) · **简体中文**

实体预览种子控制一个房间或一条走廊。地牢种子控制整座布局，并为每个实体实例分配种子。

![Entities 的预览种子和 Dungeon 的生成种子](images/seeds.png)

## 实体预览

在 **Entities → Preview** 调整种子。程序化房间据此生成轮廓、开口和装饰。手工房间和整段走廊开启自动装饰后，也可用种子检查装饰分布。

| 控件 | 作用 |
| --- | --- |
| Seed | 输入要查看的实体种子。 |
| New Seed | 换一个正整数种子并刷新当前实体预览。 |
| Preview Seed | 用当前种子重建并聚焦。修改部件后可用同一种子对照结果。 |

## 地牢生成

要在示例游戏里复现一次布局，在 **Dungeon → Seed** 填入原来的正整数，按回车，再点 **Save**。可先点 **Generate** 检查布局。示例 GameMode 启动时读取 **Dungeon Definition** 里保存的种子，默认资产是 `/DungeonCraft/Data/dungeon/DA_Compact`。

| 控件 | 作用 |
| --- | --- |
| Seed / Generate | 输入地牢种子，点 **Generate**，按当前候选与参数生成布局和实例。 |
| Random | 换一个种子。当前预览保留到下次点 **Generate**。 |
| Save | 把地牢种子、候选和生成参数保存到当前地牢定义。 |

要复现布局，地牢定义、候选资产、生成参数和种子都要与原来一致。在 **Generated instances** 选中一个实例，可在 **Selection** 查看该实例分到的种子。

在自己的游戏里，把地牢种子写入存档。读档时将它传给 `GenerateDungeon`。调用方式见[布局与实例化](Layout-and-Spawning.md)。

[房间、走廊与门](Rooms-Corridors-and-Doors.md) · [地牢生成](Dungeon-Generation.md)
