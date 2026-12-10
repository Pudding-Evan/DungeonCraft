# 地牢生成

[English](../Dungeon-Generation.md) · **简体中文**

主工具栏 **DungeonCraft → Dungeon** 打开地牢定义。左侧选候选，右侧设置生成条件，顶部用 **Generate** 生成预览。当前工程使用 `/DungeonCraft/Data/dungeon/DA_Compact`。

![Dungeon 面板的候选区、预览、布局参数和实例列表](../images/dungeon-overview.png)

**Generation candidates** 列出允许参与生成的资产，**Generated instances** 列出本次布局实际用了哪些实例。

## 候选实体

| 左侧分组 | 勾选后的用途 |
| --- | --- |
| Manual Rooms | 允许使用这些手工房间。同一个手工房间资产在一次布局中最多出现一次。 |
| Procedural Rooms | 使用这些规则生成房间，可重复使用同一个规则实例化不同房间。 |
| Corridors | 提供拼接路径所需的直段和转角。至少选一套。 |
| Doors | 提供可安装到房间入口的门。**Door Chance** 大于 0 时至少选一项。 |
| Unavailable | 仅在存在不可用候选时出现。悬停查看原因，已有无效引用可从候选中移除。 |

分页上的数字表示「已选 / 总数」。**Search names or tags** 和 **Select Tags** 筛选当前列表。**Edit** 打开该行对应的源实体。筛选只改变可见列表，勾选框才改变本次可用的资产。

候选实体应使用同样的格尺寸，可走格须连通，房间开口整个宽度内，紧邻开口外侧的每一格都须留空。手工候选数量至少覆盖 **Max Manual Rooms**。当 **Max Rooms** 大于 **Min Manual Rooms** 时要有程序化候选。房间上限超过 2 时，至少一类房间须有两个可用开口。

## 生成与视图

![生成工具栏与平面视图专属开关](../images/dungeon-toolbar.png)

| 控件 | 作用 |
| --- | --- |
| Generate | 用当前定义和 Seed 计算布局并创建预览。上方摘要列出实例数量、环路等结果，底部显示提示。 |
| Seed | 指定下一次生成的种子，修改数值会保留当前预览。 |
| Random | 为下次生成挑选新种子。点 **Generate** 才按新值生成。 |
| Save | 保存候选、生成参数和种子到地牢定义。快捷键 `Ctrl+S`。 |
| Plan / 3D | **Plan** 切到平面图，原按钮变成 **3D**，可切回三维。二者查看同一次布局。 |
| Focus | 聚焦选中实例，无选择时框住全图。`F` 聚焦，`Home` 框住全图。 |
| Room Names | 平面图中开关房间编号和名称。 |
| Opening Markers | 平面图中开关连接标记。亮线表示已接通，暗线表示封闭。 |

![同一次生成的三维预览与平面图](images/dungeon-views.png)

平面图用颜色区分手工房间、程序化房间、走廊和门。滚轮缩放，中键或右键拖动平移。单击平面图、三维模型或左侧实例行，可同步选中实例。双击三维模型或实例行可聚焦。

在右侧 **Selection** 查看源实体、实例序号、格坐标、旋转、可走格、连接数、封闭开口数和实例种子。房间另显示深度，走廊与门显示宽度。**Edit Source Entity** 在 **Entities** 页签打开所选实例的源实体。面板支持 `Ctrl+Z` 撤销、`Ctrl+Y` 或 `Ctrl+Shift+Z` 重做。

[生成参数](Generation-Settings.md) · [洞窟与雾气](Caverns-and-Fog.md) · [首页](Home.md)
