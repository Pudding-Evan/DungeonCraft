# DungeonCraft

DungeonCraft is an Unreal Engine plugin for assembling rooms, corridors, and doors from reusable parts. A seed and a dungeon definition reproduce the layout in game.

[Watch the demo on YouTube](https://www.youtube.com/watch?v=5fuY43Lvemw) · [B 站观看中文演示](https://www.bilibili.com/video/BV12SCGzzEsw/)

[English wiki](https://github.com/Pudding-Evan/DungeonCraft/wiki) · [简体中文 Wiki](https://github.com/Pudding-Evan/DungeonCraft/wiki/%E4%B8%AD%E6%96%87%E9%A6%96%E9%A1%B5) · [Element library](https://github.com/Pudding-Evan/DungeonCraft/wiki/Element-Library) · [Dungeon generation](https://github.com/Pudding-Evan/DungeonCraft/wiki/Dungeon-Generation) · [Runtime integration](https://github.com/Pudding-Evan/DungeonCraft/wiki/Runtime-Integration)

![The same dungeon in the editor's 3D view and plan view](docs/images/dungeon-views.png)

## Installation

1. Place the plugin in `<YourProject>/Plugins/DungeonCraft/` so the folder contains `DungeonCraft.uplugin`.
2. Build the project's editor target with a compatible Unreal Engine source build. The sample assets were saved with a 5.9 source build and use a newer asset format than Unreal Engine 5.8 supports.
3. In **Edit → Plugins**, enable **DungeonCraft**. The **DungeonCraft** toolbar button opens **Entities** and **Dungeon**.

## Sample

The base map is `/DungeonCraft/Samples/Maps/Dungeon`. It uses the `DA_Compact` dungeon definition. To reproduce a layout in the sample, enter its number in **Dungeon → Seed** and click **Save**. See [Seeds](https://github.com/Pudding-Evan/DungeonCraft/wiki/Seeds) for the runtime call and the separate entity preview seed.

## Editions

This repository contains the `DungeonCraftEditor` and `DungeonCraftRuntime` modules, the base sample, and its assets. The Fab edition adds the optional visibility module, exploration and wall-cutaway materials, and a second sample map. See [Visibility and occlusion](https://github.com/Pudding-Evan/DungeonCraft/wiki/Visibility-and-Occlusion).

## Offline documentation

The repository also includes the [English](docs/Home.md) and [简体中文](docs/zh-CN/Home.md) Markdown editions.
