# 资产

[English](../Assets.md) · **简体中文**

**模型资源或 Actor 类**提供外观或行为。例如静态墙网格提供几何体，交互门蓝图可以保存开门逻辑。

**Element**（组件）引用一项资源，记录用途标签和摆放属性。同一墙体 Element 可以供多间房复用。

**Entity**（实体）保存一间房、一段走廊或一扇门。它引用 Element，记录摆放、组装规则、占用格和开口。

## 组件库入口

打开 **DungeonCraft → Entities**，点左下角的宝箱图标 **Element Library** 打开 **Elements** 浮窗，再点一次即可关闭。

![Entities 整页和左下角的组件库入口](../images/entities-entry.png)

在手工房间中，可从浮窗把组件缩略图拖入视口。

![组件库关闭和打开时的宝箱图标](images/library-icons.png)

宝箱合上表示组件库已关闭，打开表示组件库已展开。

## 资产管理

[组件管理](Element-Library.md) · 创建、筛选、修改、改名、保存和删除。

## 资产规范

[组件类型与标签](Element-Types-and-Tags.md) · 三种资源类型、五类用途、装饰子标签。

[尺寸与拼接](Dimensions-and-Pivots.md) · 地板、墙、转角和门的尺寸、轴心、砖缝及墙基。

[首页](Home.md)
