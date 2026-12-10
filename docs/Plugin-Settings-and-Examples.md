# Plugin settings and examples

**English** · [简体中文](zh-CN/Plugin-Settings-and-Examples.md)

## Plugin editor

In **Edit → Plugins**, search for **DungeonCraft** and enable it.

![DungeonCraft enabled in the Plugins window](images/plugin-check.png)

The **DungeonCraft** button in the main editor toolbar opens the **Entities** and **Dungeon** tabs. In **Entities**, the **Element Library** button at the bottom left opens the [Element library](Element-Library.md).

![DungeonCraft button on the main toolbar](images/level-toolbar-guide.png)

## Project settings

Open **Edit → Project Settings → Plugins → DungeonCraft**. Select **All** to see every group.

### Data and samples

![Data folders, vegetation graph, and the sample map list in the Fab project settings](images/settings-data.png)

| Setting | Effect |
| --- | --- |
| Default Vegetation Graph | Sets the floor vegetation graph for new rooms and corridors. The supplied graph is `/DungeonCraft/Data/PCG/PCG_FloorMeadow`. |
| Element Folder | The library scans this folder for Elements and saves new ones here. Default `/DungeonCraft/Data/element`. |
| Entity Folder | The **Entities** tab finds and creates rooms, corridors, and doors here. Default `/DungeonCraft/Data/entity`. |
| Dungeon Folder | The **Dungeon** tab loads its dungeon definition from this folder. Keep one `UDungeonDefinition` here. Default `/DungeonCraft/Data/dungeon`. |
| Example Maps | Under **Samples**, each map you add gets an entry in the editor’s **Tools** menu. The GitHub edition lists only the base map. The two entries shown above are from the Fab edition. |

### Preview and toolbar

![Preview materials, toolbar icons, and lighting in Project Settings](images/settings-light.png)

| Setting | Effect |
| --- | --- |
| Preview Sky Cubemap | Sets the sky texture used by the 3D previews in **Elements**, **Entities**, and **Dungeon**. |
| Wall Base Preview Material | Masks the wall body in the element library’s wall-base preview. The GitHub default is empty. The example shown has the Fab cutaway material assigned. |
| Toolbar Icon | Sets the DungeonCraft button icon in the main editor toolbar. |
| Element Library Icon | Sets the button icon at the bottom left of **Entities** when the library is closed. |
| Element Library Open Icon | Sets the icon on the same button when the library is open. |

The three toolbar icons use PNG files. Relative paths start at the plugin folder. Restart the editor after replacing an icon.

### Preview lighting

These controls affect the editor previews only.

| Setting | Effect |
| --- | --- |
| Key Direction | Rotates the main light, changing which faces are lit and where shadows fall. |
| Key Intensity | Sets the main light’s strength. |
| Key Color | Sets the main light’s color. |
| Key Source Angle | Sets the light’s angular diameter. A larger angle softens shadow edges. |
| Sky Intensity | Sets the strength of the sky fill light. |
| Sky Color | Tints the sky fill light. |

## Sample maps

| Map | Asset path |
| --- | --- |
| Base dungeon | `/DungeonCraft/Samples/Maps/Dungeon` |
| Visibility demo (Fab edition only) | `/DungeonCraft/Visibility/Maps/DungeonVisibility` |

[Home](Home.md)
