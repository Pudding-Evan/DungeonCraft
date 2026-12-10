# Element library

**English** · [简体中文](zh-CN/Element-Library.md)

In **Entities**, click **Element Library** to open **Elements**. See [Assets](Assets.md) for the location of the chest icon.

## Browsing and filtering

![The Elements window with its toolbar, filters, thumbnails, and details](images/library.png)

| Control | Action |
| --- | --- |
| New Element | Open the creation dialog. |
| Save | Save the selected Elements. |
| Delete | Delete the selected Elements. Use `Ctrl` or `Shift` to select more than one. |
| Refresh | Rescan the directory set in **Element Folder**. |
| Search names or tags | Search display names and tags. If you enter multiple words, all of them must match. |
| Select Tags | Show Elements that match any selected tag. Click the × beside a tag to remove it or **Clear Filters** to reset the filters. |
| Element thumbnail | Click to open **Element Details**. Drag a thumbnail into a manual room or a corridor part to create a placement. |
| Element Details → Focus / × | **Focus** frames the model in the preview. The × at the upper right closes the details pane. |

## Creating an Element

Click **New Element**, choose an **Element Type**, then set the name, source resource, and tags.

![The New Element dialog with Actor selected as the type](images/create-actor-guide.png)

| Control | What to enter or expect |
| --- | --- |
| Element Type | Choose **Static Mesh**, **Skeletal Mesh**, or **Actor**. |
| Element Name / Save to | Enter a single-line name unique in this library. Directory separators are invalid. **Save to** shows the resulting asset path, including the `DA_` prefix. |
| Mesh / Skeletal Mesh / Actor Class | Choose the source for the selected type. The example has **Actor** selected and **Actor Class** set to **None**. Click **None** to assign your own Actor class. |
| Tags | Set the Element's [usage tags](Element-Types-and-Tags.md). If you switch the Element type, select the source resource for the new type. |
| Create and Save | Create the data asset, save it, and select it in the library. |
| Cancel | Close the dialog and discard the draft. |

## Editing and renaming

![Select an Element, change its display name, then edit its properties](images/rename-element.png)

① Click the thumbnail on the left. ② Enter a new display name at the top right and press **Enter**. ③ In the **Element** section, edit the resource, tags, or type-specific properties, then click **Save**.

Names are checked for duplicates without regard to case. A name such as `Wall_Panel_1m` describes the part and its size. At creation, it produces the asset `DA_Wall_Panel_1m`. Editing the display name later keeps the package name unchanged. Double-clicking a library thumbnail does not rename it.

## Deleting an Element

Select one or more Elements, click **Delete**, and review their references in Unreal's asset deletion dialog before confirming. This deletes the Element data assets. Their source meshes and Actor classes remain available. To remove a single placement from a room, use [Placed Elements](Manual-Rooms.md) in that room.

## Content Browser

DungeonCraft data assets are hidden in the Content Browser by default. Choose **All Filters → Other Filters → Show DungeonCraft Data**. The filter bar can then show or hide Elements, Entities, and dungeon definitions. Double-click a visible asset to open its DungeonCraft panel.

![Show DungeonCraft Data in the Content Browser filters](images/browser-filter.png)

The Content Browser does not rename these data assets. Edit an Element's display name in **Elements**, or rename an Entity with **Entities → Actions → Rename**.

[Assets](Assets.md)
