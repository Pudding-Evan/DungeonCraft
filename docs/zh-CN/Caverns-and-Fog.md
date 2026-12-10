# 洞窟与雾气

[English](../Caverns-and-Fog.md) · **简体中文**

在 **Dungeon** 右侧的 **Generation settings → Cavern** 设置地牢外侧的洞壁和深度雾。**World → World Settings** 可为当前地牢指定一组共享环境资源。

![Dungeon 中的外墙、深度雾与环境资源字段](../images/cavern-fields.png)

## 外墙

在 **Cavern → Outer Wall** 调整外围墙与地板的相对位置。

| 设置项 | 作用 |
| --- | --- |
| Outer Wall Offset | 地牢矩形边界到外围墙垛前缘的距离，单位米。 |
| Wall Height Above Floor | 墙顶高于行走面的距离，单位米。 |
| Wall Depth Below Floor | 墙底低于行走面的距离，单位米。 |

偏移、高度和深度均不能为负。高度和深度至少一项大于 0。改外墙尺寸后点 **Generate** 重建几何。

## 深度雾

在 **Cavern → Fog** 调整地牢外的雾。

| 设置项 | 作用 |
| --- | --- |
| Floor-Level Fog Density | 房间和走廊外侧，在地板高度处的起始雾密度。 |
| Fog Density Doubling Depth | 向下多少米后雾密度翻倍。最小 5 米，值越小，下方变浓得越快。 |
| Fog Color | 深度雾的颜色。 |
| Fog Fill | 为缺少场景光照的雾区增加补光，数值越高越明亮。 |

已有预览且外墙几何未变时，调整这四项可直接查看效果。洞窟雾在基础版也有。Fab 的探索明暗另见[视野与遮挡](Visibility-and-Occlusion.md)。

## 环境资源

当前环境资产为 `/DungeonCraft/Data/dungeon/DA_DungeonWorldSettings`。在该资产的 **Cavern Assets** 分组覆盖下列资源。图中四项均为 **None**，将使用 `Config/DefaultDungeonCraft.ini` 中对应的资源。

![洞窟环境资产中的四个覆盖槽](../images/cavern-assets.png)

| 资源槽 | 当前插件回退资源 |
| --- | --- |
| Cavern Material | `/DungeonCraft/Materials/MI_CavernRock`，洞壁岩石表面。 |
| Outer Wall Material | `/DungeonCraft/Architecture/Materials/MI_BridgeStone`，外围墙面。 |
| Exterior Fog Material | `/DungeonCraft/Materials/M_DungeonCavernFog`，洞窟外部深度雾。 |
| Fog Volume Mesh | `/Engine/BasicShapes/Cube`，承载雾材质的体积网格。 |

[地牢生成](Dungeon-Generation.md)
