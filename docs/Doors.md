# Doors

**English** · [简体中文](zh-CN/Doors.md)

Select a Door Entity in **Entities**. Set the door body, floor, and width in the right-hand panel.

![Door body and floor slots, the Width setting, and the two openings in top view](images/door-guide.png)

| Control or feature | Effect |
| --- | --- |
| Door | Assign an Element tagged `Craft.Element.Door`. It can reference a static model or an Actor class with opening and closing logic. |
| Floor | Assign an Element tagged `Craft.Element.Floor` to cover the cells beneath the door. Click a populated slot to change the selection, or choose **Clear selection** to empty it. |
| Width | Set the opening to 1 or 2 cells. The door body must fit that width. The floor is one cell deep along the direction of travel. |
| Front and back openings | The viewport shows two openings of equal width facing in opposite directions. **Openings → Advanced → Opening Rules** controls their connection tags. |

DungeonCraft checks the actual horizontal bounds of the door body. See [Dimensions and pivots](Dimensions-and-Pivots.md) for the limits. The door must match the width of the adjoining room or corridor opening. Set the chance of installing a door at a room opening in **Dungeon → Doors → Door Chance**.

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
