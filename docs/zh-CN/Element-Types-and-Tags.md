# 组件类型与标签

[English](../Element-Types-and-Tags.md) · **简体中文**

## 资源类型

![New Element 中的三种资源类型](../images/element-type.png)

在 **Elements → New Element → Element Type** 选类型。类型决定插件怎样创建场景对象，**Tags** 决定它能放进哪些选择框。

| 类型 | 资源字段 | 在地牢中的结果 |
| --- | --- | --- |
| Static Mesh | Mesh | 生成静态网格组件。建筑件、地板和仅有外观的摆件通常用此项。 |
| Skeletal Mesh | Skeletal Mesh | 使用带骨架的网格，实例生成骨骼网格组件。 |
| Actor | Actor Class | 选择可实例化的原生 Actor 类或蓝图类。插件以子 Actor 生成它，保留类的组件和逻辑。 |

例如，把交互门蓝图设为 **Actor Class**，再给 Element 加门标签，即可在门体槽选择它。纯逻辑 Actor 也可以登记。没有可见网格时不会产生几何占格。门体等需要实际尺寸的配件槽仍会检查几何尺寸。

## 组件标签

![Select Tags 展开 Prop 后的组件类别](../images/element-tags.png)

组件标签有五个主类别，其中 **Prop** 下再分地板装饰与墙壁装饰。**Select Tags** 筛选库中的组件。要给组件赋标签，到 **Element Details → Element → Tags** 修改并保存。

| 完整标签 | 用途 |
| --- | --- |
| `Craft.Element.Floor` | 地板。房间铺地、走廊通道和门下地板使用此类。 |
| `Craft.Element.Wall` | 墙。用 **Wall Shape** 继续区分直墙、外角和内角。 |
| `Craft.Element.Door` | 门体。用于门实体的 **Door** 槽。 |
| `Craft.Element.Support` | 柱、支撑等结构件。可单独摆放，自动铺墙槽使用 Wall 类别。 |
| `Craft.Element.Prop` | 一般摆件。用于手工摆放。自动装饰按下面两个子标签筛选。 |
| `Craft.Element.Prop.FloorDecor` | 地面装饰候选。草和花还要求静态网格 Element。 |
| `Craft.Element.Prop.WallDecor` | 墙面装饰候选，包括挂旗、墙饰以及自备内角装饰。 |

每个 Element 必须指定一个主类别，可再加这个类别下的子标签。缺少主类别，或同时使用 Floor 和 Wall 这类不同的主类别，校验都会失败，组件无法保存。添加自己的地面或墙面装饰时，也按上表选用相应的子标签。

## 实体与开口标签

**Entities → Entity Tags** 用 `Craft.Entities.Room`、`Craft.Entities.Corridor`、`Craft.Entities.Door` 区分房间、走廊和门。手工房间与程序化房间共享 Room 标签，创建时选模式。

**Opening Rules** 使用另一组 `Craft.Opening.*` 标签，控制可相接的开口。默认配对及允许、禁止规则见[格子与开口](Cells-and-Openings.md)。

[资产](Assets.md)
