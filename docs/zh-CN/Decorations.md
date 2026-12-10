# 装饰物

[English](../Decorations.md) · **简体中文**

在 **Entities → Decorations** 开启 **Generate Decorations**，再展开地板或墙壁的分组。房间支持两组，走廊支持地板装饰，门没有自动装饰设置。

## 地板装饰

![地板装饰中的植被图、草花及密度设置](images/decor-floor-guide.png)

| 字段 | 作用 |
| --- | --- |
| Floor Decorations | 允许在可用地面上生成装饰。 |
| Floor Vegetation Graph | 指定地表植被的 PCG 图。新建房间和走廊可继承插件设置里的默认图。 |
| Grass Meshes | 草簇的静态网格 Element 候选。 |
| Flower Meshes | 花的静态网格 Element 候选。 |
| Grass Patches per 10 m² | 每 10 平方米的草丛数，范围 0–20。 |
| Patch Radius (cm) | 每个草丛的散布半径，范围 10–200 厘米。 |
| Grass Tufts per m² at Center | 草丛中心每平方米的草簇数，范围 0–200。 |
| Flowers per m² at Center | 草丛中心每平方米的花朵数，范围 0–30。 |
| Pebbles | 沿地砖接缝布置的装饰 Element 候选。 |
| Stone Groups per 10 m² | 每 10 平方米的碎石组数，范围 0–20。每组 3–5 件，靠近静态地板记录的砖缝。 |

地板候选使用 `Craft.Element.Prop.FloorDecor`。点资源行打开列表，可勾多项。点击行下方已选缩略图可移除该项。装饰选择器按标签查找工程内的 Element。

## 墙壁装饰

![墙面装饰中的候选、数量和内角概率](../images/decor-wall-guide.png)

| 字段 | 作用 |
| --- | --- |
| Wall Decorations | 在房间合适的墙段上布置装饰。 |
| Banners | 挂旗候选，使用 `Craft.Element.Prop.WallDecor`。 |
| Max Banners Per Wall | 每面墙最多布置多少面挂旗，范围 0–16。 |
| Wall Accents | 挂旗以外的墙面小件候选。 |
| Corner Moss | 可选的自备墙脚装饰槽。两臂从内角朝本地 +X、−Y 延伸。 |
| Corner Moss Chance | 该内角装饰的出现概率。0 表示不生成，1 表示每个可用位置都尝试。 |

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
