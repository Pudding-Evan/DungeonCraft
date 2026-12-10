# Visibility and occlusion

**English** · [简体中文](zh-CN/Visibility-and-Occlusion.md)

The **Fab edition** adds exploration shading and foreground wall cutaways. Both editions include the base dungeon map, caverns, and exterior depth fog.

## Fab assets

| Item | Location and purpose |
| --- | --- |
| Demo map | `/DungeonCraft/Visibility/Maps/DungeonVisibility` demonstrates door sightlines and wall cutaways. |
| GameMode | `/DungeonCraft/Visibility/BP_VisibilityGameMode` supplies the visibility settings and materials. |
| Exploration material | `/DungeonCraft/Visibility/Materials/M_DungeonExplorationBrightness` darkens explored areas outside the current field of view. |
| Wall material | `/DungeonCraft/Visibility/Materials/M_DungeonWallCutaway` hides the body of a foreground wall while keeping its base visible. |
| Runtime module | `DungeonCraftVisibility` implements the effect. The GitHub plugin contains the editor and the core runtime modules. |

## Sight and doors

![Fab demo with the door closed and the same doorway open](images/visibility-door.png)

A closed door blocks sight. Opening it lets the character see through the doorway. Currently visible floor remains at normal brightness. Previously explored floor outside the current field of view is dimmed.

Open **BP_VisibilityGameMode → Class Defaults → Visibility** to adjust these settings. The effect runs in a renderable standalone world (`NM_Standalone`), including standalone play in the editor. It is disabled on network clients and servers.

![Visibility materials and sight settings in the Fab sample GameMode](images/visibility-settings.png)

| Setting | Effect |
| --- | --- |
| Exploration Material | Selects the post-process material for exploration shading. |
| Wall Cutaway Material | Selects the material used to hide foreground wall bodies. |
| Sight Radius | Sets how far the character can see, in meters. |
| Edge Feather Width | Sets the transition width at the edge of the visible area, in meters. |
| Explored Brightness | Sets the brightness of previously explored areas outside the current view. Use 0–1. |

## Walls and wall bases

![A foreground wall cut away to its base and an unobstructed full wall](images/visibility-wall.png)

When a foreground wall hides the character, its base stays visible. The body returns as the character moves clear. In **Elements → Element Details**, enable **Blocks Sight** and list the wall-body slots in **Wall Body Material Slots**. Give the base its own material slot. **Preview Wall Base** checks the result when a preview material is configured. See [Dimensions and pivots](Dimensions-and-Pivots.md).

For a door that blocks sight only while closed, use an Actor Element with **Blocks Sight** enabled and expose a reflected Boolean property named `DoorOpen` on the door class. The visibility module also looks for optional door-leaf mesh components named `LeftLeaf` and `RightLeaf`. In the Fab source, the implementation is in `Source/DungeonCraftVisibility/DungeonExploration.cpp`.

[Rendering](Rendering.md) · [Instances and cleanup](Instances-and-Cleanup.md)
