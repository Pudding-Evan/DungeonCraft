# Dimensions and pivots

**English** · [简体中文](zh-CN/Dimensions-and-Pivots.md)

## Floors

![A floor mesh and its Floor Seams entries in Element Details](images/floor-spec.png)

In **Element Details → Element**, assign the source **Mesh**. On a Static Mesh floor, each **Floor Seams** entry records the **Start** and **End** of a joint in mesh-local centimeters. Give each seam two distinct endpoints with finite coordinates. DungeonCraft can place pebbles along these joints.

**Cell Size cm** sets the length of one grid cell on the Entity. For a 100 cm grid, a 100 × 100 cm tile makes joints easy to check. The room's floor slot scales the tile's horizontal bounds to fit one cell and aligns its top surface with the walkable height.

A bottom-center pivot is useful for freestanding props. DungeonCraft reads the source's local bounding box, including its offset from the pivot. There is no manual size field in the Element library.

## Sample dimensions

![Approx Size for a sample floor tile and a straight wall in the Static Mesh Editor](images/mesh-bounds.png)

The sample tile measures **100 × 100 × 12 cm**. Its local Z runs from −12 to 0, with the pivot at the center of the top surface. The wall measures **100 × 50 × 320 cm**. Its local Z runs from 0 to 320, with a bottom-center pivot. The tile's top and the wall's base meet at Z = 0.

## Walls and corners

![Wall Shape, Wall Placement, material slots, and Blocks Sight on a wall Element](images/wall-spec.png)

| Setting or dimension | Requirement |
| --- | --- |
| Straight wall length | The long horizontal side of a **Wall 1m** or **Wall 2m** piece must measure 100 or 200 cm, within 0.1 cm. Use matching heights and a cell size that divides the wall length evenly. The two sizes can use different placement modes. |
| Wall Shape | Choose **Straight**, **Outer Corner** for a convex corner, or **Inner Corner** for a concave corner. **Unspecified** permits free placement. Assembly slots require an explicit shape. Corner height is fitted to the straight walls. Check that both ends line up. |
| Wall Placement | **Separate Outside Cell** places the wall in its own cell outside the walkable floor. **On Floor Edge** places it on the outer edge of the floor and leaves the cell center walkable. |
| Blocks Sight | Marks the Element as a sight blocker for the Fab visibility system. A wall that must leave its base visible needs a Static Mesh with separate body and base material slots. |
| Wall Body Material Slots | List the names of the wall-body slots to hide. Leave at least one base slot out of the list. |

Build straight pieces with the long side along local X where practical. Align a corner at the joint between its two arms. Assign the pieces in **Room Pieces** and check the seams, heights, and corner orientation together.

![Full wall and wall-base previews of the same mesh](images/wall-comparison.png)

**Preview Wall Base** hides the wall body. **Preview Full Wall** restores it. The toggle is available on a sight-blocking Static Mesh wall when **Wall Base Preview Material** is assigned in [Plugin Settings](Plugin-Settings-and-Examples.md). The GitHub edition does not include a preset for that material. In-game visibility and wall cutaways are [Fab features](Visibility-and-Occlusion.md).

## Doors

On a door Entity, assign **Door** and **Floor** in **Entities**. The door slot aligns the longer horizontal side of the door body across the opening. A door N cells wide must span more than N − 1 cells and no more than N cells. Its depth in the direction of travel must fit within one cell. The upper size checks allow a 0.1 cm tolerance.

On a 100 cm grid, a two-cell door must be wider than 100 cm and no wider than approximately 200 cm, with a depth of approximately 100 cm or less. The floor fills the row of walkable cells under the door. See [Doors](Doors.md) for the width and opening controls.

[Assets](Assets.md)
