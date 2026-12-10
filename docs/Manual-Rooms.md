# Manual rooms

**English** · [简体中文](zh-CN/Manual-Rooms.md)

In **Entities**, select a **Manual** room and choose **Select** to work with individual placements. To paint floors and walls together, see [Room brushes](Room-Brushes.md).

## Placement and selection

![A selected placement with its transform gizmo, target group, and placement list](images/room-placement.png)

| Action or control | Result |
| --- | --- |
| Drag a thumbnail from **Element Library** into the viewport | Create a placement on the current placement plane. Both **Select** and **Brush → Paint** accept a drop. |
| Click a mesh or drag a selection box from empty space | Select one or more placements. Hold `Shift` to add to the selection or `Ctrl`-click to toggle an item. |
| Click a row in **Placed Elements** | Select the same item in the list and viewport. Double-click the row or press `F` to frame it. |
| Focus, duplicate, and delete icons in **Placed Elements** | Frame (`F`), duplicate (`Ctrl+D`), or delete (`Delete`) the selected placements. |
| Local Transform | Below the list, change a placement's position, rotation, or scale relative to the Entity origin. In the viewport, use `W`, `E`, and `R` to switch gizmos. |
| Type Tag Override | Override the usage tag for this placement alone. An empty override inherits the Element's tag. |

`Ctrl+D` offsets the copy by one cell along the Entity's local X axis. Moving or editing the transform or tag of a rectangle-brush placement detaches it from the painted area. Duplicating one detaches only the copy.

## Groups

In **Placed Elements → Place in**, choose the destination group. Drag-and-drop, the single-Element brush, and the rectangle brush all place new items in this group.

![The destination group selector, placement tree, and group management menu](images/groups.png)

| Action or control | Result |
| --- | --- |
| Manage groups → Group Name → New Group | Create a named group. |
| Click / double-click a group name | Click to make it the current group. Double-click to select all its placements. |
| Pencil icon / Rename Current Group | Change the group's name. |
| Move to Group | Move selected placements to the group set in **Place in**. You can also drag placement rows onto a group. |
| Remove Current Group | Remove the group. Its placements move to **Ungrouped** and remain in the viewport. |

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
