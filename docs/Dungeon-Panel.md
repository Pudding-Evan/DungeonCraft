# Dungeon panel

**English** · [简体中文](zh-CN/Dungeon-Panel.md)

**Dungeon** edits a dungeon definition and previews a generated layout. The controls live in [`Source/DungeonCraftEditor/`](../Source/DungeonCraftEditor). The layout and the actors shown in the preview are built by [`Source/DungeonCraftRuntime/`](../Source/DungeonCraftRuntime).

![Dungeon toolbar, candidate and instance lists, preview, and details](images/dungeon-overview.png)

## Controls and source

| Editor feature | Source in `DungeonCraftEditor` |
| --- | --- |
| **Seed**, **Random**, **Generate**, **Save**, **Plan / 3D**, **Focus** | [`Views/Dungeons/SDungeonPanel.cpp`](../Source/DungeonCraftEditor/Views/Dungeons/SDungeonPanel.cpp) binds the controls. [`Presenters/Dungeons/DungeonPresenter.cpp`](../Source/DungeonCraftEditor/Presenters/Dungeons/DungeonPresenter.cpp) tracks the definition, the seed, generation requests and the selection. [`Services/DungeonDefinitionEditor.cpp`](../Source/DungeonCraftEditor/Services/DungeonDefinitionEditor.cpp) updates and saves the definition. |
| Candidate tabs, checkboxes, filters and **Edit** | [`Views/Dungeons/SDungeonEntityChecklist.cpp`](../Source/DungeonCraftEditor/Views/Dungeons/SDungeonEntityChecklist.cpp) builds the candidate list. The presenter applies changes to the definition. Runtime validation is in [`Source/DungeonCraftRuntime/Generation/DungeonDefinition.cpp`](../Source/DungeonCraftRuntime/Generation/DungeonDefinition.cpp). |
| **Generated instances**, **Room Names**, **Opening Markers** and 3D picking | [`Models/Dungeons/DungeonPageItems.h`](../Source/DungeonCraftEditor/Models/Dungeons/DungeonPageItems.h) supplies list entries. [`Views/Dungeons/SDungeonFloorPlan.cpp`](../Source/DungeonCraftEditor/Views/Dungeons/SDungeonFloorPlan.cpp) draws the plan. [`SDungeonViewport.cpp`](../Source/DungeonCraftEditor/Views/Dungeons/SDungeonViewport.cpp) in the same directory handles 3D selection and framing. The list and both views share a selected instance. |
| Generation settings, cavern fog and **Edit Source Entity** | `Views/Dungeons/SDungeonPanel.cpp` builds the details pane. The presenter distinguishes changes that need a new layout from fog changes it can apply to the existing cavern. |

## Preview generation

1. **Generate** gives the preview world's `UDungeonWorldSubsystem` the active `UDungeonDefinition` and its `PreviewSeed`. **Random** replaces this seed for the next generation. **Save** writes the current seed, candidates and settings to the definition asset.
2. In `Source/DungeonCraftRuntime/`, [`Generation/DungeonGenerator.cpp`](../Source/DungeonCraftRuntime/Generation/DungeonGenerator.cpp) lays out rooms, corridors and doors. [`Entity/DungeonEntityOpeningMatcher.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityOpeningMatcher.cpp) checks which openings can connect. [`Generation/DungeonLayout.h`](../Source/DungeonCraftRuntime/Generation/DungeonLayout.h) defines the resulting instances, transforms, connections and warnings.
3. [`Generation/DungeonWorldSubsystem.cpp`](../Source/DungeonCraftRuntime/Generation/DungeonWorldSubsystem.cpp) spawns the entity actors and the cavern. [`Generation/DungeonValley.cpp`](../Source/DungeonCraftRuntime/Generation/DungeonValley.cpp) builds the surrounding geometry. **Plan** and **3D** then show two views of the same layout.

[Dungeon generation](Dungeon-Generation.md) · [Layout and spawning](Layout-and-Spawning.md) · [Editor architecture](Editor-Architecture.md)
