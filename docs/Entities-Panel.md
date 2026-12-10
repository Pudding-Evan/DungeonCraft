# Entities panel

**English** · [简体中文](zh-CN/Entities-Panel.md)

**Entities** edits room, corridor and door assets. [`Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonEntityPanel.cpp) builds the panel. [`Presenters/Entities/EntityPresenter.cpp`](../Source/DungeonCraftEditor/Presenters/Entities/EntityPresenter.cpp) in the editor module manages the current entity and the tools available for it.

![Entities viewport with the transform gizmo, placement group and Placed Elements list](images/room-placement.png)

## Assets and details

The paths in this table are relative to [`Source/DungeonCraftEditor/`](../Source/DungeonCraftEditor).

| Editor feature | Source |
| --- | --- |
| **New**, **Actions**, **Save**, entity names | `Views/Entities/SDungeonEntityPanel.cpp` builds the controls. [`Services/Entities/EntityAssetEditor.cpp`](../Source/DungeonCraftEditor/Services/Entities/EntityAssetEditor.cpp) creates, renames and saves the data assets. |
| **Element Library**, drag-and-drop and part pickers | [`Presenters/Entities/ElementPalettePresenter.cpp`](../Source/DungeonCraftEditor/Presenters/Entities/ElementPalettePresenter.cpp) tracks the active element. [`Views/Entities/SDungeonElementPicker.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonElementPicker.cpp) builds the picker. [`Services/Entities/EntityPartSlots.cpp`](../Source/DungeonCraftEditor/Services/Entities/EntityPartSlots.cpp) checks the category and dimensions before assigning a part. |
| Room, corridor, door, decoration and seed settings | [`Views/Entities/SDungeonEntitySettings.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonEntitySettings.cpp) builds the settings. [`Services/Entities/EntityEdit.cpp`](../Source/DungeonCraftEditor/Services/Entities/EntityEdit.cpp) applies edits. Runtime rule types live in [`Source/DungeonCraftRuntime/Entity/DungeonEntityRules.h`](../Source/DungeonCraftRuntime/Entity/DungeonEntityRules.h). |
| Groups, placements and transforms | [`Views/Entities/SDungeonPlacementTree.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonPlacementTree.cpp) and [`SDungeonPlacementDetails.cpp`](../Source/DungeonCraftEditor/Views/Entities/SDungeonPlacementDetails.cpp) build the list and details. [`Models/Entities/EntityPageItems.h`](../Source/DungeonCraftEditor/Models/Entities/EntityPageItems.h) describes the tree items. `Services/Entities/EntityEdit.cpp` changes the placements. |

## Viewport tools

Start in [`Source/DungeonCraftEditor/Views/Entities/Viewport/`](../Source/DungeonCraftEditor/Views/Entities/Viewport).

| Tool | Implementation |
| --- | --- |
| Tools, camera and orientation widget | [`SDungeonEntityViewport.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityViewport.cpp), [`SDungeonEntityViewportToolbar.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityViewportToolbar.cpp) and [`SDungeonViewDirectionControl.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonViewDirectionControl.cpp) build the controls. [`DungeonEntityViewportClient.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/DungeonEntityViewportClient.cpp) routes input. [`EntityViewportPreview.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityViewportPreview.cpp) updates the rendered scene. |
| **Select**, box selection and snapping | [`EntitySelectionTool.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntitySelectionTool.cpp) handles selection. [`EntityViewportSnapping.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityViewportSnapping.cpp) and [`Services/Entities/DungeonEdgeSnap.cpp`](../Source/DungeonCraftEditor/Services/Entities/DungeonEdgeSnap.cpp) in the editor module implement snapping. [`Services/Entities/EntityEditGesture.cpp`](../Source/DungeonCraftEditor/Services/Entities/EntityEditGesture.cpp) groups an edit for undo. |
| **Brush → Paint / Rectangle** | [`EntityElementBrushTool.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityElementBrushTool.cpp) places individual Elements. [`EntityRoomBrushTool.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityRoomBrushTool.cpp) handles rectangle strokes. The editor service [`Services/Entities/RoomBrush.cpp`](../Source/DungeonCraftEditor/Services/Entities/RoomBrush.cpp) rebuilds the floor and boundary walls. |
| **Cells / Openings** | [`SDungeonEntityGridPanel.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/SDungeonEntityGridPanel.cpp) builds the grid controls. [`EntityGridBrushTool.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityGridBrushTool.cpp) paints cells and [`EntityOpeningTool.cpp`](../Source/DungeonCraftEditor/Views/Entities/Viewport/EntityOpeningTool.cpp) places or removes opening markers. Runtime grid and opening types are in [`Entity/DungeonEntityGrid.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityGrid.cpp) and [`Entity/DungeonEntityOpening.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityOpening.cpp). |

## Entity builds

The shared implementation is in [`Source/DungeonCraftRuntime/Entity/`](../Source/DungeonCraftRuntime/Entity). [`DungeonEntityBuilder.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilder.cpp) assembles an entity, [`DungeonEntityBuilderRoom.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderRoom.cpp) creates a room footprint, and [`DungeonEntityBuilderOpenings.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderOpenings.cpp) handles openings. [`DungeonEntityBuilderDecor.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityBuilderDecor.cpp) and [`DungeonVegetationSampler.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonVegetationSampler.cpp) generate decorations and vegetation samples. The result is an `FDungeonEntityInstanceData` snapshot. [`DungeonEntityActor.cpp`](../Source/DungeonCraftRuntime/Entity/DungeonEntityActor.cpp) turns that snapshot into scene components.

[Rooms, Corridors and Doors](Rooms-Corridors-and-Doors.md) · [Editor architecture](Editor-Architecture.md)
