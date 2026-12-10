# Element types and tags

**English** · [简体中文](zh-CN/Element-Types-and-Tags.md)

## Resource types

Choose **Elements → New Element → Element Type**. The type determines what DungeonCraft creates in the level. The tags determine which part slots accept it.

![The three Element Type options in New Element](images/element-type.png)

| Element Type | Source field | Result |
| --- | --- | --- |
| Static Mesh | Mesh | Creates a Static Mesh Component. Use it for floors, structural parts, or props that only need a model. |
| Skeletal Mesh | Skeletal Mesh | Creates a Skeletal Mesh Component for a model with a skeleton. |
| Actor | Actor Class | Creates an instance of the class as a child Actor, including its components and logic. You can use your own spawnable Blueprint or native Actor class. |

For an interactive door, choose its Blueprint class as **Actor Class** and give the Element the Door tag. It will then appear in a door body slot. An Actor with logic alone can also be registered. With no visible mesh, it contributes no geometric footprint. A part slot that requires dimensions, such as the door body slot, still requires valid bounds.

## Element tags

![Element categories and the FloorDecor and WallDecor tags under Prop](images/element-tags.png)

**Select Tags** filters the library. To assign tags to an Element, edit **Element Details → Element → Tags** and save it.

| Gameplay tag | Use |
| --- | --- |
| `Craft.Element.Floor` | Room floors, corridor floors, and the floor under a door. |
| `Craft.Element.Wall` | Wall pieces. Set **Wall Shape** to identify a straight wall, outer corner, or inner corner. |
| `Craft.Element.Door` | The **Door** slot on a door Entity. |
| `Craft.Element.Support` | Columns and other structural supports for manual placement. Automatic wall assembly uses the Wall category. |
| `Craft.Element.Prop` | Props for manual placement. The automatic decoration pickers use the two child tags below. |
| `Craft.Element.Prop.FloorDecor` | Floor decoration candidates. Grass and flower candidates must also be Static Mesh Elements. |
| `Craft.Element.Prop.WallDecor` | Wall decoration candidates such as banners, wall accents, and custom pieces for inside corners. |

Give each Element one primary category. It may also have tags under that category. An Element tagged as both Floor and Wall fails validation and cannot be saved.

## Entity and opening tags

**Entities → Entity Tags** uses `Craft.Entities.Room`, `Craft.Entities.Corridor`, and `Craft.Entities.Door`. Manual and procedural rooms share the Room tag. Choose the room mode when creating the Entity.

**Opening Rules** uses separate `Craft.Opening.*` tags to determine which openings can connect. See [Cells and openings](Cells-and-Openings.md) for the default pairs and the allowed and blocked lists.

[Assets](Assets.md)
