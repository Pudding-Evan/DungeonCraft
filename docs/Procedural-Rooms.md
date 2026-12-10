# Procedural rooms

**English** · [简体中文](zh-CN/Procedural-Rooms.md)

Select a **Procedural** room in **Entities**. On the right, **Room Pieces** supplies the building parts, **Generation** sets the floor shape, and **Openings** sets the number and width of possible connections. The preview uses the current settings and Entity seed.

![A procedural room footprint with its room pieces and generation settings](images/proc-overview.png)

## Room pieces

**Floors** accepts multiple floor variants. **Wall 1m** and **Wall 2m** take straight pieces of the corresponding lengths. **Outer Corner** fills convex corners and **Inner Corner** fills concave corners.

Click a slot thumbnail to open a picker filtered by tag and wall shape. The editor also checks the chosen piece's dimensions when you assign it. See [Dimensions and pivots](Dimensions-and-Pivots.md).

## Shape and size

![The Generation and Openings settings on a procedural room](images/proc-fields.png)

| Setting | Effect |
| --- | --- |
| Room Shape | **Rectangle** builds a single rectangle. **Rectangle Union** joins overlapping rectangles into a connected floor with inside and outside corners. |
| Minimum Width / Depth (cells) | Lower bounds on the width and depth of the rectangle enclosing all walkable cells. Perimeter walls are excluded. |
| Maximum Width / Depth (cells) | Upper bounds on the same dimensions. Maximum width × maximum depth must be no more than 1,024 cells. |
| Min Rectangles / Max Rectangles | For **Rectangle Union**, choose a count range from 2 to 32. The maximum cannot be less than the minimum. |
| Minimum Rectangle Side (cells) | Minimum width and depth of each rectangle in a union, at least 3 cells. |

The size range must accommodate whole 1 m wall modules. **Rectangle Union** requires 100 cm cells. Each minimum room dimension must be at least **Minimum Rectangle Side + Max Rectangles − 1**. A minimum side of 3 and a maximum of 4 rectangles therefore require a room at least 6 cells wide and 6 cells deep.

## Openings and preview

| Setting | Effect |
| --- | --- |
| Min Openings | Minimum number of generated openings, from 0 to 64. |
| Max Openings | Maximum number of openings, from **Min Openings** to 64. Allow enough perimeter wall for that many openings and the spaces between them. |
| Opening Width (cells) | Width of each opening, from 1 to 64 cells. It must span whole 1 m wall modules, with at least 1 m of wall between openings and beside corners. |
| Advanced → Opening Rules | Sets the tags and matching rules for the generated openings. |
| Preview → Seed / New Seed / Preview Seed | Set, replace, or rerun the current Entity seed. See [Seeds](Seeds.md). |

Set both opening counts to 0 to preview a closed room. A room selected for dungeon generation needs at least one usable opening.

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
