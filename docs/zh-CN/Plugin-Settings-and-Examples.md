# 插件设置与示例

[English](../Plugin-Settings-and-Examples.md) · **简体中文**

## 插件入口

在 **Edit → Plugins** 搜索并勾选 **DungeonCraft**。

![Plugins 中的 DungeonCraft 勾选框](../images/plugin-check.png)

主工具栏的 **DungeonCraft** 按钮打开插件编辑器，里面有 **Entities** 和 **Dungeon** 两个页签。点 **Entities** 左下角的 **Element Library** 打开[组件库](Element-Library.md)。

![主编辑器工具栏上的 DungeonCraft 图标](../images/level-toolbar-guide.png)

## 项目设置

打开 **Edit → Project Settings → Plugins → DungeonCraft**。选择 **All** 可查看所有分组。

### 数据与示例

![项目设置中的 Data 和 Samples 分组](../images/settings-data.png)

在 **Data** 中设置资产目录和默认植被图。

| 设置项 | 作用 |
| --- | --- |
| Element Folder | 组件库从这里扫描 Element，新建组件也写入这里。当前为 `/DungeonCraft/Data/element`。 |
| Entity Folder | 房间、走廊和门的扫描及新建目录。当前为 `/DungeonCraft/Data/entity`。 |
| Dungeon Folder | **Dungeon** 面板从这里读取地牢定义。目录内应只有一个 `UDungeonDefinition`，当前目录为 `/DungeonCraft/Data/dungeon`。 |
| Default Vegetation Graph | 新建房间和走廊使用的地板植被图。当前为 `/DungeonCraft/Data/PCG/PCG_FloorMeadow`。 |

**Samples → Example Maps** 中的每张地图都会出现在主菜单 **Tools** 中。GitHub 版默认只有基础地图。上图中的两项来自 Fab 版。

### 预览与图标

![项目设置中的 Preview、Toolbar 和 Lighting 分组](../images/settings-light.png)

| 设置项 | 作用 |
| --- | --- |
| Preview Sky Cubemap | **Preview** 中的天空立方体纹理，用于 Elements、Entities 和 Dungeon 三处三维预览。 |
| Wall Base Preview Material | **Preview** 中的墙基预览材质，在组件库预览墙基时用于隐藏墙身材质槽。GitHub 版默认留空，上图已指定 Fab 版的墙身遮挡材质。 |
| Toolbar Icon | **Toolbar** 中的主编辑器工具栏图标。 |
| Element Library Icon | 组件库关闭时，Entities 左下角显示的图标。 |
| Element Library Open Icon | 组件库打开时，同一位置显示的图标。 |

**Toolbar** 的三个图标使用 PNG。相对路径从插件根目录算起，更换后重启编辑器。

### 预览灯光

**Lighting** 只控制编辑器预览中的主光和天空补光。

| 设置项 | 作用 |
| --- | --- |
| Key Direction | 旋转主光源，改变受光面和阴影方向。 |
| Key Intensity | 主光源强度。 |
| Key Color | 主光源颜色。 |
| Key Source Angle | 主光源的角直径，影响阴影边缘的软硬。 |
| Sky Intensity | 天空补光强度。 |
| Sky Color | 天空补光颜色。 |

## 示例地图

| 地图 | 资产路径 |
| --- | --- |
| 基础地图 | `/DungeonCraft/Samples/Maps/Dungeon` |
| Fab 视野地图 | `/DungeonCraft/Visibility/Maps/DungeonVisibility` |

[首页](Home.md)
