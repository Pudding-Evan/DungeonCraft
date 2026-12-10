# Runtime integration

**English** · [简体中文](zh-CN/Runtime-Integration.md)

Each game world owns its own `UDungeonWorldSubsystem`. The Dungeon editor tab uses a separate preview world. To generate in a game map, assign the sample GameMode or call the subsystem from your own game code.

## Sample GameMode

Set **World Settings → Game Mode → GameMode Override** on your map to `/DungeonCraft/Samples/BP_DungeonGameMode`.

![GameMode Override in the map's World Settings](images/map-mode.png)

To keep the sample's startup and spawn behavior but use your own dungeon or character, derive a Blueprint from that GameMode. Assign the child as the map's **GameMode Override**, then open the child's **Class Defaults**.

| Setting | Effect |
| --- | --- |
| **Dungeon → Dungeon Definition** | Selects the definition to generate. The supplied GameMode references `/DungeonCraft/Data/dungeon/DA_Compact`. |
| **Default Pawn Class** | Selects the pawn to spawn at the entrance. |

![Default Pawn Class and Dungeon Definition in the sample GameMode defaults](images/game-defaults.png)

`ADungeonSampleGameMode::StartPlay` generates the layout using `DungeonDefinition->PreviewSeed`, then spawns the actors. To use the same seed you set in the editor, edit **Dungeon → Seed** and click **Save** on the definition used by your GameMode. **Generate** previews that seed. **Random** chooses a new value. `RestartPlayer` uses the generated entrance for the player spawn.

The map's **GameMode Override** controls startup and player spawning. The **World Settings** asset assigned inside a dungeon definition supplies cavern materials and the fog mesh. The GitHub base map is `/DungeonCraft/Samples/Maps/Dungeon`. Its assets were saved with an Unreal Engine 5.9 source build and cannot be loaded unchanged in Unreal Engine 5.8. See [Visibility and occlusion](Visibility-and-Occlusion.md) for the additional Fab sample.

## Custom GameMode or game system

Add the runtime module to your game module's `.Build.cs`. Use a public dependency if your module's public headers expose DungeonCraft types.

```csharp
PrivateDependencyModuleNames.Add("DungeonCraftRuntime");
```

Generation and queries are C++ APIs. A Blueprint-only project can use the sample GameMode and set its **Dungeon Definition** in **Class Defaults**.

| Task | Guide |
| --- | --- |
| Get the subsystem, generate a layout and spawn actors | [Layout and spawning](Layout-and-Spawning.md) |
| Place a player or check whether an adjacent cell can be entered | [Entrance and walkable cells](Entrance-and-Walkable-Cells.md) |
| Read the spawned components, listen for regeneration and release references | [Instances and cleanup](Instances-and-Cleanup.md) |

[Home](Home.md)
