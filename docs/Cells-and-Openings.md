# Cells and openings

**English** · [简体中文](zh-CN/Cells-and-Openings.md)

## Cell types

Select a manual room or a corridor part in **Entities**. Click **Cells** (`O`) at the upper left of the viewport. In top or perspective view, left-click or drag to paint cells with the selected type.

![The four cell types and the grid overlay in Cells mode](images/grid-tools.png)

| Control | Result |
| --- | --- |
| Walk | Marks a cell as walkable and adds it to the runtime walk grid. |
| Border | Marks a structural boundary, such as a perimeter wall. The cell is impassable. |
| Placement | Reserves an impassable cell for a placed object. |
| Empty | Clears the cell. `Delete` clears the cell under the cursor. |
| Filled Cells / Wireframe | Switches the overlay between filled cells and outlines. The cell types stay the same. The panel also reports per-layer counts, total **Occupied** cells, **Bounds**, and XY coordinate ranges. |
| Cell Size cm | Sets the length of one cell. Entities that connect in the same dungeon must use the same cell size. |

Room or door pieces, rectangle-brush content, opening markers, and corridor part geometry lock the cell size. Changing it while it is still editable clears cell overrides that used the old coordinates. In a corridor part, the fixed passage stays walkable. You can paint occupancy outside it.

## Manual room openings

Choose **Openings → Add**, set **Width (cells)**, and click the outer edge of a row of walkable cells to place an outward-facing connection marker.

![The Add and Remove controls, opening width, and room boundary](images/opening-tools.png)

Choose **Remove** and click an existing marker, or hold `Ctrl` and left-click it. A green marker is an existing opening. Orange previews the marker that will be removed.

![An existing opening in green and the removal preview in orange](images/opening-colors.png)

Opening markers do not move or remove a manually placed wall. For a wall created with **Rectangle**, repaint that area in the same group at the same height to cut a new opening or fill an old one.

## Connection rules

![Opening Rules with Tag, Allowed Tags, and Blocked Tags](images/opening-rules.png)

Expand **Openings → Advanced → Opening Rules** on the right to set the defaults for new openings. In a manual room, expand an existing opening to edit its tags separately. **First Cell**, **Outward**, and **Width In Cells** show its start cell, direction, and width. To move or resize it, click **Remove** in the viewport, then **Add** the replacement with the new position and width.

| Field | Meaning |
| --- | --- |
| Tag | The type of this opening. |
| Allowed Tags | Set at least one tag that the other opening may have. Each opening must allow the other's tag. |
| Blocked Tags | Rejects matching openings even if the tag is also allowed. |

All default opening tags use the prefix `Craft.Opening.`.

| Entity | Own tag | Allowed by default |
| --- | --- | --- |
| Room | Standard | Door, Passage |
| Corridor | Passage | Standard, Door, Passage |
| Door | Door | Standard, Passage |

To connect, the openings must be equally wide, line up, face each other, and have open space on the outside. Their Entities must use the same cell size. The generator rejects direct room-to-room and door-to-door connections even if their tags allow them. It seals unused room openings in the finished layout.

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
