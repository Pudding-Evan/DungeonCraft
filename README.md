# DungeonCraft

DungeonCraft is an Unreal Engine plugin for assembling rooms, corridors, and doors from reusable parts. A seed and a dungeon definition reproduce the layout in game.

[English wiki](docs/Home.md) · [简体中文 Wiki](docs/zh-CN/Home.md) · [Element library](docs/Element-Library.md) · [Dungeon generation](docs/Dungeon-Generation.md) · [Runtime integration](docs/Runtime-Integration.md)

![The same dungeon in the editor's 3D view and plan view](docs/images/dungeon-views.png)

## Installation

1. Place the plugin in `<YourProject>/Plugins/DungeonCraft/` so the folder contains `DungeonCraft.uplugin`.
2. Build the project's editor target with a compatible Unreal Engine source build. The sample assets were saved with a 5.9 source build and use a newer asset format than Unreal Engine 5.8 supports.
3. In **Edit → Plugins**, enable **DungeonCraft**. The **DungeonCraft** toolbar button opens **Entities** and **Dungeon**.

## Sample

The base map is `/DungeonCraft/Samples/Maps/Dungeon`. It uses the `DA_Compact` dungeon definition. To reproduce a layout in the sample, enter its number in **Dungeon → Seed** and click **Save**. See [Seeds](docs/Seeds.md) for the runtime call and the separate entity preview seed.

## Editions

This repository contains the `DungeonCraftEditor` and `DungeonCraftRuntime` modules, the base sample, and its assets. The Fab edition adds the optional visibility module, exploration and wall-cutaway materials, and a second sample map. See [Visibility and occlusion](docs/Visibility-and-Occlusion.md).
