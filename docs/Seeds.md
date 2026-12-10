# Seeds

**English** · [简体中文](zh-CN/Seeds.md)

The seed at the top of **Dungeon** controls the whole layout. The seed under **Entities → Preview** lets you inspect one room or corridor on its own.

![The entity preview seed beside the dungeon generation seed](images/seeds.png)

## Dungeon seed

To reproduce an editor layout in the sample game, enter the original number in **Dungeon → Seed**, press `Enter`, and click **Save**. **Generate** lets you check the layout before saving. The sample GameMode reads the saved seed from its **Dungeon Definition** at startup. The supplied definition is `/DungeonCraft/Data/dungeon/DA_Compact`.

| Control | Result |
| --- | --- |
| Seed | Sets the positive integer to use on the next generation. The current preview stays on screen. |
| Random | Picks a new seed. Click **Generate** to see the resulting dungeon. |
| Generate | Builds a preview from the current seed, candidates, and settings. |
| Save | Writes the seed, candidate selection, and settings to the dungeon definition. |

Reproducing a layout requires the same definition, candidates, generation settings, and seed. Each generated instance receives its own seed. Select the instance under **Generated instances** to read that value in **Selection**.

For a saved game, store the dungeon seed in the save data and pass it to `GenerateDungeon` when loading. See [Layout and spawning](Layout-and-Spawning.md).

## Entity preview seed

In **Entities → Preview**, a procedural room uses the seed for its footprint, openings, and decorations. For a manual room or a full corridor, the seed changes automatic decoration when that feature is enabled.

| Control | Result |
| --- | --- |
| Seed | Sets the seed for this entity preview. |
| New Seed | Picks a new positive integer and refreshes the preview. |
| Preview Seed | Rebuilds and frames the entity using the current number. Keep it fixed to compare changes to the parts or settings. |

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md) · [Dungeon generation](Dungeon-Generation.md)
