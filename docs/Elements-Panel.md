# Elements panel

**English** · [简体中文](zh-CN/Elements-Panel.md)

Open **Entities → Element Library** to create and edit reusable Elements. The paths below are relative to [`Source/DungeonCraftEditor/`](../Source/DungeonCraftEditor). For the user controls, see [Element library](Element-Library.md).

![Elements window with the command bar, element list and details pane](images/library.png)

## Library and asset editing

| Editor feature | Source |
| --- | --- |
| **New Element**, **Element Type**, **Create and Save** | [`Views/Elements/SDungeonElementCreateDialog.cpp`](../Source/DungeonCraftEditor/Views/Elements/SDungeonElementCreateDialog.cpp) builds the dialog. [`Presenters/Elements/ElementCreatePresenter.cpp`](../Source/DungeonCraftEditor/Presenters/Elements/ElementCreatePresenter.cpp) replaces the draft when its type changes. [`Services/ElementAssetEditor.cpp`](../Source/DungeonCraftEditor/Services/ElementAssetEditor.cpp) validates the name, derives the package path and creates the asset. |
| Select a thumbnail, edit details, **Save**, **Delete**, **Refresh** | [`Views/Elements/SDungeonElementPanel.cpp`](../Source/DungeonCraftEditor/Views/Elements/SDungeonElementPanel.cpp) builds the library. [`Presenters/Elements/ElementLibraryPresenter.cpp`](../Source/DungeonCraftEditor/Presenters/Elements/ElementLibraryPresenter.cpp) tracks the selection and routes commands to `Services/ElementAssetEditor.cpp`. [`Services/DungeonCraftAssetSubsystem.cpp`](../Source/DungeonCraftEditor/Services/DungeonCraftAssetSubsystem.cpp) notifies other panels when an asset changes. |
| Name and tag filters | [`Shared/Widgets/SDungeonAssetBrowser.h`](../Source/DungeonCraftEditor/Shared/Widgets/SDungeonAssetBrowser.h) and [`SDungeonTagFilter.cpp`](../Source/DungeonCraftEditor/Shared/Widgets/SDungeonTagFilter.cpp) in the same directory build the controls. [`Models/DungeonAssetFilter.h`](../Source/DungeonCraftEditor/Models/DungeonAssetFilter.h) matches the search terms and tags. [`Models/Elements/ElementListItem.h`](../Source/DungeonCraftEditor/Models/Elements/ElementListItem.h) supplies a row. |
| Thumbnails and drag-and-drop | [`Shared/Widgets/SDungeonElementThumbnail.cpp`](../Source/DungeonCraftEditor/Shared/Widgets/SDungeonElementThumbnail.cpp) and [`DungeonAssetView.cpp`](../Source/DungeonCraftEditor/Shared/Widgets/DungeonAssetView.cpp) handle thumbnails and their interaction. [`Services/DungeonAssetMetadata.h`](../Source/DungeonCraftEditor/Services/DungeonAssetMetadata.h) supplies display names and types. [`Shared/Widgets/DungeonElementTagStyle.cpp`](../Source/DungeonCraftEditor/Shared/Widgets/DungeonElementTagStyle.cpp) supplies tag styling. |
| Model preview, **Focus**, **Preview Wall Base** | [`Views/Elements/SDungeonElementViewport.cpp`](../Source/DungeonCraftEditor/Views/Elements/SDungeonElementViewport.cpp) handles the viewport. [`Shared/Preview/DungeonElementPreview.cpp`](../Source/DungeonCraftEditor/Shared/Preview/DungeonElementPreview.cpp) creates the preview object. [`DungeonPreviewScene.cpp`](../Source/DungeonCraftEditor/Shared/Preview/DungeonPreviewScene.cpp) in that directory supplies the sky and lighting. |

## Element data

[`Source/DungeonCraftRuntime/Element/DungeonElement.h`](../Source/DungeonCraftRuntime/Element/DungeonElement.h) declares the static mesh, skeletal mesh and Actor element classes, their editable properties and the conditions for displaying them. [`DungeonElement.cpp`](../Source/DungeonCraftRuntime/Element/DungeonElement.cpp) in the same directory measures local bounds and validates the source asset. [`Source/DungeonCraftRuntime/DungeonCraftTags.cpp`](../Source/DungeonCraftRuntime/DungeonCraftTags.cpp) defines the built-in tags used by the library and part pickers.

[Editor architecture](Editor-Architecture.md)
