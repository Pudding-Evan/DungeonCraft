# Instances and cleanup

**English** · [简体中文](zh-CN/Instances-and-Cleanup.md)

## Spawned actors

After `SpawnDungeonActors` succeeds, `GetDungeonActors()` returns weak pointers to the spawned `ADungeonEntityActor` objects. Check `Get()` or `IsValid()` before use. Reacquire them after regeneration.

| API | Result |
| --- | --- |
| `GetSourceEntity()` | Identifies the Entity asset that produced this scene instance. |
| `GetInstanceData()` | Returns this instance's `Grid`, `Openings`, `Placements`, `Decorations` and `VegetationSeed`. Grid coordinates in this snapshot are local to the entity. |
| `GetPlacementComponent(Index)` | Returns the scene component for a valid placement index. Static mesh and skeletal mesh Elements create the corresponding mesh components. An Actor Element creates a child actor component. |
| `ForEachWallDecoration` / `GetVegetationCount` | Visits wall decoration components or counts vegetation instances created so far. PCG vegetation is displayed with instanced static meshes. |

Select a generated actor in the level and expand **Details → Instance Data → Placements** or **Decorations** to inspect its snapshot. To edit a placement's **Local Transform** in the source entity, open **Entities**.

To build a single entity independently, call `FDungeonEntityBuilder::Build` to obtain an `FDungeonEntityInstanceData` snapshot, then pass the source asset, snapshot and error output to `ADungeonEntityActor::BuildInstance`.

## Events and lifetime

| When | What to do |
| --- | --- |
| Before generating | Bind consumers such as a minimap to the subsystem's `OnDungeonActorsSpawned` and `OnDungeonClearing` delegates. |
| `OnDungeonActorsSpawned` | Fetch the current layout, grid and actors to populate the minimap or register interactions. A second successful spawn also sends this notification. |
| `OnDungeonClearing` | Release old actor references, instance indices and cached layout data. The notification is sent before actors are destroyed. It can also fire on a clear with no previous dungeon. |
| Leaving a floor | Call `ClearDungeon()`. It destroys the entity actors and cavern, restores any height fog it temporarily hid, and resets the entrance, walk grid and layout. |
| World shutdown | The subsystem calls `ClearDungeon()` from `Deinitialize`. Listeners should remove their own delegate bindings when they stop using the subsystem. |

## Cavern fog

`UpdateCavernFog(Settings, Error)` validates density, doubling depth, color and fill and updates the fog material if one exists. `MatchesCavernWall(Settings)` compares wall height and depth with the generated settings. Regenerate to change the geometry. The matching editor controls are in [Caverns and fog](Caverns-and-Fog.md).

[Runtime integration](Runtime-Integration.md)
