# Editor architecture

**English** · [简体中文](zh-CN/Editor-Architecture.md)

The main **DungeonCraft** toolbar button opens a window with two tabs, **Entities** and **Dungeon**. **Element Library** in the lower-left corner of **Entities** opens **Elements** as a separate window.

## Modules

[`Source/DungeonCraftEditor/`](../Source/DungeonCraftEditor) contains the editor UI. [`DungeonCraftEditorModule.cpp`](../Source/DungeonCraftEditor/DungeonCraftEditorModule.cpp) registers the toolbar button, the editor tab and the sample maps in **Tools**. [`Widgets/SDungeonCraftEditor.cpp`](../Source/DungeonCraftEditor/Widgets/SDungeonCraftEditor.cpp) builds the two tabs. [`Views/Entities/SDungeonEntityPanel.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp) opens and closes the element library.

[`Source/DungeonCraftRuntime/`](../Source/DungeonCraftRuntime) contains the asset classes, entity builders, layout generator and world subsystem. Editor previews and games use the same runtime code.

## Model, view and presenter

| Layer | Directory in `DungeonCraftEditor` | Responsibility |
| --- | --- | --- |
| View | [`Views/`](../Source/DungeonCraftEditor/Views) | Builds Slate widgets, receives input and draws previews. Start here to change a button or an editor gesture. |
| Presenter | [`Presenters/`](../Source/DungeonCraftEditor/Presenters) | Handles commands from the view, tracks selection and previews, and asks services to edit or save assets. |
| Model | [`Models/`](../Source/DungeonCraftEditor/Models) | Defines list entries, tree items and filters used by the panels. The saved Element, Entity and dungeon assets are runtime classes. |
| Editor services | [`Services/`](../Source/DungeonCraftEditor/Services) | Read and write assets, record undoable edits, and change parts, placements and cells. |
| Shared UI | [`Shared/Widgets/`](../Source/DungeonCraftEditor/Shared/Widgets) and [`Shared/Preview/`](../Source/DungeonCraftEditor/Shared/Preview) | Provide tag pickers, thumbnails, preview scenes and lighting. |

## Panels

| Panel | View | Presenter | Main editing service |
| --- | --- | --- | --- |
| [Elements](Elements-Panel.md) | [`Views/Elements/`](../Source/DungeonCraftEditor/Views/Elements) | [`Presenters/Elements/`](../Source/DungeonCraftEditor/Presenters/Elements) | [`Services/ElementAssetEditor.cpp`](../Source/DungeonCraftEditor/Services/ElementAssetEditor.cpp) |
| [Entities](Entities-Panel.md) | [`Views/Entities/`](../Source/DungeonCraftEditor/Views/Entities) | [`Presenters/Entities/`](../Source/DungeonCraftEditor/Presenters/Entities) | [`Services/Entities/`](../Source/DungeonCraftEditor/Services/Entities) |
| [Dungeon](Dungeon-Panel.md) | [`Views/Dungeons/`](../Source/DungeonCraftEditor/Views/Dungeons) | [`Presenters/Dungeons/`](../Source/DungeonCraftEditor/Presenters/Dungeons) | [`Services/DungeonDefinitionEditor.cpp`](../Source/DungeonCraftEditor/Services/DungeonDefinitionEditor.cpp) |

Project settings are declared in [`Settings/DungeonCraftEditorSettings.h`](../Source/DungeonCraftEditor/Settings/DungeonCraftEditorSettings.h). The plugin ships its defaults in [`Config/DefaultDungeonCraft.ini`](../Config/DefaultDungeonCraft.ini). For Content Browser filtering and opening DungeonCraft assets, see [`Assets/DungeonCraftAsset.cpp`](../Source/DungeonCraftEditor/Assets/DungeonCraftAsset.cpp).

[Runtime integration](Runtime-Integration.md) · [Home](Home.md)
