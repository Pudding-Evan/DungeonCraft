# Room brushes

**English** · [简体中文](zh-CN/Room-Brushes.md)

In a manual room, choose **Brush** at the upper left of the viewport. Set the destination group in **Placed Elements → Place in** before painting.

## Single-Element brush

![Paint mode with the placement plane and Rotate Brush controls](images/brush-paint.png)

Choose **Paint** (`B`) and click a thumbnail in **Element Library**. The **Brush** row shows the selected Element. Left-click in the viewport to place one, or drag to paint along the grid. Click **Rotate Brush (R)** or press `R` to rotate the next placement.

**Plane Z cm** sets the placement height in top or perspective view. In a side view, **Plane X cm** or **Plane Y cm** sets the offset along the axis perpendicular to that view.

## Rectangle brush

![Rectangle mode with floor, straight wall, and corner slots](images/brush-room.png)

| Control or gesture | Action |
| --- | --- |
| Rectangle | Left-drag a rectangle. On release, the brush tiles the floor and rebuilds the perimeter walls. |
| Floors | Select one or more floor variants. The brush distributes the selected variants across the painted area. |
| Wall 1m / Wall 2m | Assign straight pieces for the two lengths. The brush combines them to fit the remaining edge length. |
| Outer Corner / Inner Corner | Set the pieces for convex and concave corners. |
| `Shift` + right-drag | Erase the painted area under the drag. The brush rebuilds the perimeter for the current group at the current height. |

Click a part slot to open its candidate picker. In **Rectangle** mode, clicking a floor or wall thumbnail in the library also assigns it to the matching slot. **Clear selection** empties the slot.

Paint adjoining rectangles to extend the same floor area. When the brush rebuilds walls in the same group and at the same height, it leaves gaps for [opening markers](Cells-and-Openings.md).

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
