# Decorations

**English** · [简体中文](zh-CN/Decorations.md)

In **Entities → Decorations**, turn on **Generate Decorations** and expand the floor or wall section. Rooms support both, corridors support floor decorations, and doors have no automatic decoration settings.

## Floor decorations

![Floor decoration controls for vegetation, candidate meshes, density, and pebbles](images/decor-floor-guide.png)

| Setting | Effect |
| --- | --- |
| Floor Decorations | Enables decoration on available floor space. |
| Floor Vegetation Graph | Selects the PCG graph for ground vegetation. New rooms and corridors can inherit the graph from the plugin settings. |
| Grass Meshes / Flower Meshes | Select the Static Mesh Elements to use for grass tufts and flowers. |
| Grass Patches per 10 m² | Sets the number of grass patches per 10 square meters, from 0 to 20. |
| Patch Radius (cm) | Sets the spread of each patch, from 10 to 200 cm. |
| Grass Tufts per m² at Center | Sets grass density at the center of a patch, from 0 to 200 tufts per square meter. |
| Flowers per m² at Center | Sets flower density at the center of a patch, from 0 to 30 flowers per square meter. |
| Pebbles | Supplies candidate Elements to scatter along joints recorded on static floor meshes. |
| Stone Groups per 10 m² | Sets the number of pebble groups per 10 square meters, from 0 to 20. Each group scatters 3–5 pieces close to a floor joint. |

Floor candidates use `Craft.Element.Prop.FloorDecor`. Click the resource row to open the picker and check one or more entries. Click a selected thumbnail below the row to remove it. The picker finds matching Elements in your project.

## Wall decorations

![Wall decoration controls for banners, accents, and inside corners](images/decor-wall-guide.png)

| Setting | Effect |
| --- | --- |
| Wall Decorations | Places decorations on suitable wall sections in a room. |
| Banners | Select wall-mounted Elements tagged `Craft.Element.Prop.WallDecor` for the banner slots. |
| Max Banners Per Wall | Caps the number of banners on each wall, from 0 to 16. |
| Wall Accents | Selects smaller wall-mounted decorations in addition to the banners. |
| Corner Moss | Optional slot for your own inside-corner decoration. Its two arms should extend from the corner along local +X and −Y. |
| Corner Moss Chance | Sets the chance of using that slot. At 0 it is skipped. At 1 every eligible inside corner is tried. |

[Rooms, corridors, and doors](Rooms-Corridors-and-Doors.md)
