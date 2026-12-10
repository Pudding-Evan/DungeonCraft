# Dungeon generation

**English** · [简体中文](zh-CN/Dungeon-Generation.md)

Open **DungeonCraft → Dungeon**. Select the allowed rooms, corridors, and doors under **Generation candidates**, set the layout rules on the right, then click **Generate**. **Generated instances** lists the pieces actually placed. The supplied dungeon definition is `/DungeonCraft/Data/dungeon/DA_Compact`.

![Candidate list, plan view, generation settings, and generated instances](images/dungeon-overview.png)

## Candidates

| Candidate tab | What a checked entry contributes |
| --- | --- |
| Manual Rooms | A hand-built room. Each manual room asset can appear once per layout. |
| Procedural Rooms | A room definition the generator can reuse to produce different instances. |
| Corridors | Straight and corner pieces for routing connections. Select at least one corridor definition. |
| Doors | Doors that fit a room entrance. Select at least one when **Door Chance** is above zero. |
| Unavailable | Appears when an asset cannot be used. Hover for the reason. You can remove an invalid reference that was previously selected. |

Each tab shows the number selected and the total available. **Search names or tags** and **Select Tags** filter the list. Checkboxes determine which assets participate. **Edit** opens the source entity.

Candidates must use the same cell size and have a connected set of walkable cells. Keep every cell immediately outside a room opening clear across its full width. Select enough manual rooms to meet **Max Manual Rooms**. Include a procedural room if **Max Rooms** exceeds **Min Manual Rooms**. For layouts that can exceed two rooms, at least one room candidate must support two or more openings.

## Generation and views

![Dungeon toolbar in plan view](images/dungeon-toolbar.png)

| Control | Result |
| --- | --- |
| Generate | Creates the layout and preview using the current definition and seed. The summary reports instance and loop counts. The status line reports any unmet targets. |
| Seed | Sets the number for the next generation. Changing it leaves the current preview intact. |
| Random | Picks a new seed. Click **Generate** to use it. |
| Save | Writes the candidates, settings, and seed to the definition. Shortcut `Ctrl+S`. |
| Plan / 3D | Click **Plan** for a top-down view. The button changes to **3D** so you can return to the same layout in three dimensions. |
| Focus | Frames the selected instance, or the whole layout when nothing is selected. `F` focuses the selection. `Home` frames the whole layout. |
| Room Names | Shows or hides room numbers and names in plan view. |
| Opening Markers | Shows or hides connection markers in plan view. Bright lines mark connected openings. Dim lines mark sealed openings. |

![The same generated layout in 3D and plan view](images/dungeon-views.png)

In plan view, colors distinguish manual rooms, procedural rooms, corridors, and doors. Scroll to zoom. Drag with the middle or right mouse button to pan. Click an instance in the plan, the 3D view, or the list to select it in all three. Double-click a 3D instance or its list entry to frame it.

**Selection** shows the source entity, instance number, grid coordinates, rotation, walkable cell count, connections, sealed openings, and instance seed. Rooms also show depth. Corridors and doors show width. **Edit Source Entity** opens the selected instance’s source Entity in the **Entities** tab. Use `Ctrl+Z` to undo an edit and `Ctrl+Y` or `Ctrl+Shift+Z` to redo it.

[Generation settings](Generation-Settings.md) · [Caverns and fog](Caverns-and-Fog.md) · [Seeds](Seeds.md) · [Home](Home.md)
