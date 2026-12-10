# Corridors

**English** · [简体中文](zh-CN/Corridors.md)

Select a Corridor Entity in **Entities**. The three part buttons at the right open individual pieces for editing. **Preview** returns to the assembled path.

![The Corner part, its passage, and the part selection buttons](images/corridor-parts.png)

## Straight sections and corners

| Control | Effect |
| --- | --- |
| 1 Cell | Edit a one-cell straight section. The generator uses it to fill the remaining length of a run. |
| 3 Cells | Edit a three-cell straight section. Longer runs use it wherever it fits. |
| Corner | Edit a left turn. A right turn uses the same piece in reverse. |
| Select / Brush / Cells | Place and select Elements, paint individual Elements, or edit cells outside the passage. Each of the three parts stores its own placements, groups, and cell overrides. |
| Preview | Leave part editing and assemble the path described by **Segments**. |

Each part needs a floor. **Width** sets the passage width to 1 or 2 cells for all three parts. It locks as soon as any part contains placements or custom cells.

## Path preview

![Segments, Length, Turn After, Width, and the corridor preview seed](images/corridor-segments.png)

| Control | Effect |
| --- | --- |
| Segments | Add or remove straight runs. Keep at least one. The array order is the order of travel. |
| Length | Set the length of each straight run to at least one cell. Total straight-run length may not exceed 64 cells. |
| Turn After | Set **Left** or **Right** between runs. Set the last run to **None**. |
| Width | Shows the passage width shared by the straight pieces and the corner. |
| Preview Seed | In the complete-corridor preview, enable automatic decoration to display this control. Click it to rebuild the path and its floor decorations with the current seed. |

The assembled path has an opening of the same width at each end. **Segments** describes this Entity preview. The dungeon chooses actual corridor lengths and turns from its [Generation settings](Generation-Settings.md).

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
