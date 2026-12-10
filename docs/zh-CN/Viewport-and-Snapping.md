# 视口与吸附

[English](../Viewport-and-Snapping.md) · **简体中文**

**Entities** 中，手工房间和走廊部件可编辑摆放。整段走廊、门和程序化房间显示生成结果，可调整镜头并聚焦。

## 工具与吸附

![Select 模式下的工具栏和吸附设置](../images/snap-tools.png)

| 控件 | 作用 |
| --- | --- |
| Select / Brush / Cells / Openings | 分别选择摆放、绘制组件、编辑格子、编辑手工房间开口。只显示当前实体支持的工具。 |
| View options / Frame all | 前者提供 **Focus Selection / Cells**，后者把整个实体放入视野。相邻弯箭头 **Undo** 和 **Redo** 分别撤销和重做。 |
| 移动、旋转、缩放图标 | 切换所选摆件的手柄。开启吸附后，旋转按 **Angle °** 的角度步进（1–180°），缩放按 **Step 0.1** 步进。 |
| 磁铁 / Grid | 磁铁控制吸附总开关，**Grid** 按模型投影边界对齐格线，会计入轴心到边缘的偏移。单独轻按 `Shift` 也可切换吸附。 |
| Edges / Range cm | 移动或拖入时，对齐临近组件的边缘。范围按厘米计，值越大，越远也能捕捉到边。 |
| Cell Size cm | 设置实体一格的厘米数，同时影响笔刷、占用与开口。已有固定几何时会锁定，详见[格子与开口](Cells-and-Openings.md)。 |

![旋转角度与缩放步长的工具栏](images/snap-transform.png)

## 镜头与快捷键

![方向球、投影切换和视口选项](images/view-direction.png)

拖动视口右上角的方向球可环绕查看。点轴端切到对应方向，点球下的 **Orthographic / 5** 或 **Perspective / 5** 切换投影。

| 操作 | 快捷键 |
| --- | --- |
| 聚焦所选摆件或格子 / 框住整个实体 | `F` / `Home` |
| 正视、侧视、顶视及反向观察 | 小键盘 `1`、`3`、`7`，与 `Ctrl` 同按看反面 |
| 透视与正交切换 | 小键盘 `5` |
| 移动 / 旋转 / 缩放 | **Select** 中按 `W` / `E` / `R` |
| 组件笔刷 / 格子工具 | `B` / `O` |
| 旋转组件笔刷 | **Paint** 中按 `R` |
| 复制 / 删除当前摆放 | `Ctrl+D` / `Delete` |
| 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Y` 或 `Ctrl+Shift+Z` |
| 保存当前实体 | `Ctrl+S` |
| 取消进行中的拖动或绘制 | `Esc`。在 **Cells / Openings / Rectangle** 空闲时返回 **Select**。这三个工具在透视或顶视的水平面工作。 |

[房间、走廊与门](Rooms-Corridors-and-Doors.md)
