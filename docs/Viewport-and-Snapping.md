# Viewport and snapping

**English** · [简体中文](zh-CN/Viewport-and-Snapping.md)

The **Entities** viewport supports placement editing in manual rooms and individual corridor parts. A complete corridor, a door, or a procedural room opens as a generated preview with camera and focus controls.

## Tools and snapping

![Selection, transform, snapping, and grid settings in the viewport toolbar](images/snap-tools.png)

| Control | Action |
| --- | --- |
| Select / Brush / Cells / Openings | Select placements, paint Elements, edit cells, or edit manual room openings. Only tools supported by the current Entity appear. |
| View options / Frame all | **View options → Focus Selection / Cells** frames the selection. **Frame all** fits the entire Entity in view. The adjacent **Undo** and **Redo** arrows reverse or reapply edits. |
| Move, rotate, and scale gizmos | Change how you transform selected placements. With snapping on, **Angle °** sets the rotation increment (1–180°). Scale snaps in steps of 0.1. |
| Magnet / Grid | The magnet toggles snapping. **Grid** aligns the projected edges of the model's bounds to grid lines, accounting for an off-center pivot. Tapping `Shift` on its own also toggles snapping. |
| Edges / Range cm | Snap a moving or newly dropped Element to the edge of a nearby placement. **Range cm** sets how far to look for an edge. |
| Cell Size cm | Set the Entity's grid spacing for brushes, occupancy, and openings. See [Cells and openings](Cells-and-Openings.md) for when this field locks. |

![Angle in rotate mode and Step 0.1 in scale mode](images/snap-transform.png)

## Camera and shortcuts

![The viewport orientation control and the Focus Selection / Cells command](images/view-direction.png)

Drag the orientation control at the upper right to orbit. Click an axis end to align the camera with it. Click **Orthographic / 5** or **Perspective / 5** beneath the control to switch projection.

| Action | Shortcut |
| --- | --- |
| Frame the selected placements or cells / frame the entire Entity | `F` / `Home` |
| Front / side / top view | Numpad `1` / `3` / `7`. Hold `Ctrl` for the opposite view. |
| Switch between perspective and orthographic | Numpad `5` |
| Move / rotate / scale | `W` / `E` / `R` in **Select** |
| Element brush / cell tool | `B` / `O` |
| Rotate the brush | `R` in **Paint** |
| Duplicate / delete selected placements | `Ctrl+D` / `Delete` |
| Undo / redo | `Ctrl+Z` / `Ctrl+Y` or `Ctrl+Shift+Z` |
| Save the Entity | `Ctrl+S` |
| Cancel a drag or paint operation | `Esc`. When **Cells**, **Openings**, or **Rectangle** is idle, `Esc` returns to **Select**. |

**Cells**, **Openings**, and **Rectangle** edit a horizontal plane in perspective or top view.

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
