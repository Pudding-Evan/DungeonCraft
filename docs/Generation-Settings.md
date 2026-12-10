# Generation settings

**English** · [简体中文](zh-CN/Generation-Settings.md)

In **Dungeon**, choose the candidates on the left and edit **Generation settings** on the right. Keep **Seed** fixed and click **Generate** after each change to compare layouts.

![Rooms, Layout, Corridors, Doors, and advanced Search settings](images/generation-fields.png)

## Rooms

Room counts exclude doors and corridors.

| Setting | Effect |
| --- | --- |
| Min Rooms | Minimum total number of rooms. Use 2–64. |
| Max Rooms | Maximum total number of rooms. Use a value from **Min Rooms** to 64. |
| Min Manual Rooms | Minimum number of hand-built rooms. Use 0 through **Min Rooms**. |
| Max Manual Rooms | Maximum number of hand-built rooms. Use a value from **Min Manual Rooms** to **Max Rooms**, and select at least this many distinct manual room candidates. |
| Max Connections per Room | Caps connections to a single room at 2–8. A room can only use the openings it has. |

## Layout

| Setting | Effect |
| --- | --- |
| Branching | Ranges from 0 to 1. Higher values favor branching closer to the entrance. Lower values favor extending a path farther from the entrance. |
| Local Symmetry | Ranges from 0 to 1. Higher values favor continuing along the entrance axis or placing branches on opposite sides. Matching openings and enough free space are still required. |
| Loop Count | Targets 0–16 extra connections that form loops. The status line reports how many loops the generator actually placed. |

## Corridors and doors

| Setting | Effect |
| --- | --- |
| Min Corridor Length | Minimum total length of the straight runs in a connection, in cells. The minimum is 1. |
| Max Corridor Length | Maximum combined length of the straight runs, up to 64 cells. It must be at least **Min Corridor Length**. |
| Max Corridor Turns | Allows up to 0, 1, or 2 turns per connection. |
| Door Chance | Under **Doors**, sets the chance of installing a door at a room entrance when both a door and a direct corridor connection fit. Use 0–1. |

## Search

Expand the advanced properties under **Search**. Larger budgets let the generator try more alternatives and can increase generation time.

| Setting | Effect |
| --- | --- |
| Candidate Budget | Limits placement attempts for each expansion. Loop searches can try up to twice this many pairs of openings. Range 16–512. |
| Retry Count | Limits layout search attempts. Range 1–16. |

[Dungeon generation](Dungeon-Generation.md)
