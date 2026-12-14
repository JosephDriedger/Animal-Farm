# Build mode (#51)

Press **B** to open the build panel on the right of the screen. The player can still walk around while it's open, so they can move the preview into place.

1. **Choose** a plot or building. Farmland and animal pens are always available, and so are roads and decorations (listed under **Roads & Decorations**; see [farm-buildings.md](farm-buildings.md)). Each building blueprint item in the player's inventory (bought at the shop) unlocks that building. The list scrolls when it outgrows the panel.
2. **Size** plots with Width +/− and Length +/− (1×1 up to 12×12 tiles). Buildings use a fixed footprint.
3. **Confirm** (button or Enter) places it once the spot is valid; you can then pick the next thing to build. **Cancel** (button or Esc) goes back to the list. B, or Esc from the list, closes build mode.

## Moving and removing (#30, #31)

Under **Change what's built** in the build list:

- **Move**: face a plot or building and confirm to pick it up. The preview then carries it at its size; walk it somewhere clear and confirm to set it down. Cancel (Esc) leaves it where it was.
- **Remove**: face a plot or building and confirm to take it down. Its tiles go back to cleared ground. The tool stays chosen so you can remove several things in a row.

The preview covers whatever you face: amber when it can be removed, green when it can be picked up, red with the reason when it can't.

## Placement rules (#32)

| Case | Rule |
| --- | --- |
| Overlapping | Plots and buildings never overlap. Every tile must be cleared and free. A moved plot may overlap its own old tiles, so it can shuffle over by one. |
| Resizing a plot | Size is chosen only when a plot is first placed. A carried plot keeps its size. To change it, harvest it, remove it and place it again. |
| Moving | Everything comes along: crops with their growth and water, stored items, animals in a pen and a workstation's farmhands. |
| Removing farmland with crops | Refused ("Harvest the crops first, or move the plot instead"). |
| Removing a building that holds items (barn, feed trough, workstation) | Refused until its storage is empty. |
| Removing a pen with animals | Refused; move the pen instead. |
| Removing a workstation | Its farmhands leave with it. |
| Materials | Nothing is refunded or lost. Plots are free, and blueprints are unlocks that are never used up. |
| Level-placed pieces | Only what was built in build mode, plus any farmland plot on the grid, can be moved or removed. Pens placed in the level (the starter pen) stay put. Nothing can be built or moved onto them, the shop stall or the shopkeeper ("A pen is already here", "The shop stands here"). |

## The starting clearing (#34)

A new farm is overgrown except for a small clearing. On `Lvl_Main` the clearing holds the player start, the shop stall with the shopkeeper, and the starter pen with its two sheep, and leaves room for a first field. Everything else has to be cleared with the hoe before anything is built on it.

The clearing is set on the tile grid (`BP_TileGrid` in the level) under **Grid | Start**:

| Property | Meaning | Default |
| --- | --- | --- |
| `StartAreaMin` / `StartAreaMax` | The cells that start cleared, both corners included. Max below Min means no clearing. | (-3, -3) to (2, 3): 6 × 7 tiles of 3.2 m on `Lvl_Main` |
| `StartAreaEdgeChance` | Chance that a cell just outside a side starts cleared too, so the edge looks ragged. The same cells every time. | 0.35 |

Moving the shop or the starter pen in the level means moving the clearing with it. `AnimalFarm.Level.BaseLevel` plays `Lvl_Main` and checks that the player start, the shop and the pen are in the clearing, that the land further out is overgrown, and that a field still fits.

Saves keep every cleared tile, so the clearing only matters for a new game. Slots saved before the clearing existed get it for free, because those cells were never saved as overgrown.

Placement systems implement this through `IFarmPlacement::FindPlaced`, `CanRemoveAt`/`RemoveAt` and `CanMove`/`Move`. `AGridPlacement` moves a plot's tiles with `ATileGrid::MovePlot`. Moved buildings keep their saved record up to date, so a save after a move restores the new layout.

## Building costs

Plots and buildings are paid for with the wood and stone that clearing land drops, so clearing feeds building, as the design document describes. Prices live in `/Game/_Main/Data/DT_BuildCosts` (`FBuildCostRow`, one row per build option ID; its CSV sits beside it). An option with no row is free.

Each row has a flat price plus a price per tile and per edge tile, rounded up, so a plot's price follows the size picked:

| Option | Wood | Stone | 3 × 3 costs |
| --- | --- | --- | --- |
| Farmland | ½ per tile | – | 5 wood |
| Animal pen | 1 per fence (edge) tile | – | 8 wood |
| Barn | 20 | 15 | 20 wood, 15 stone |
| Warehouse | 45 | 30 | 45 wood, 30 stone |
| Shipping cart | 12 | 4 | 12 wood, 4 stone |
| Mill | 30 | 25 | 30 wood, 25 stone |
| Cheese press | 12 | 10 | 12 wood, 10 stone |
| Loom | 15 | 4 | 15 wood, 4 stone |
| Feed trough | 6 | 2 | 6 wood, 2 stone |
| Sprinkler | 2 | 4 | 2 wood, 4 stone |
| Farmhand workstation | 10 | 4 | 10 wood, 4 stone |
| Greenhouse | 40 | 30 | 40 wood, 30 stone (4 × 3) |
| Cobblestone road | – | 1 per tile | 9 stone |
| Gravel path | – | ½ per tile | 5 stone |
| Decorations | see [farm-buildings.md](farm-buildings.md#decorations) | | |

- The build panel lists each building's price and shows the price of what's being placed, which changes as a plot is resized.
- The preview turns red with "Needs N more: clear land or buy them at the shop" when the inventory is short, and confirming does nothing.
- The materials leave the inventory when the plot or building is placed.
- Moving is free. Removing gives the full price back; what doesn't fit in the inventory drops at the player's feet.
- Tilling a single tile with the hoe stays free, so the first day works without materials.

## Contract with the placement system (#27–#29)

`UBuildModeComponent` (`APlayerCharacter::BuildModeComponent`) holds the state and never touches the world. The placement code binds to its events:

| Event / call | Placement system should |
| --- | --- |
| `OnPreviewChanged(Option, Size)` | Show or resize the preview for `Option.ID` with a `Size` footprint (in tiles). Fires on selection and on every resize. |
| `SetPlacementValidity(bValid, Reason)` | Call whenever the preview moves or is resized. `Reason` is shown in red when the spot is invalid (e.g. "Tiles are overgrown"). After a resize nothing counts as valid until this is called again. |
| `OnConfirmed(Option, Size)` | Place the plot or building at the previewed spot. Only fires while the placement is valid. |
| `OnCancelled` | Hide the preview. Also fires when build mode closes in the middle of a placement. |
| `OnStateChanged(State)` | `Inactive` / `Selecting` / `Placing`. Hide the preview whenever the state isn't `Placing`. |

`FBuildOption` contains `ID` (`Farmland`, `AnimalPen`, or the blueprint's item ID such as `BarnBlueprint`), `DisplayName`, `bIsPlot`, `Size`, `Blueprint` (the unlocking item, or null for plots), and `Tool` (`Build`, `Move` or `Remove`).

`OnConfirmed` also fires for the tools. With `Remove`, remove what the preview faces. With `Move` and nothing carried, call `StartCarrying(What, Size, From)` to pick it up. While `IsCarrying()`, move it from `GetCarryFrom()` to the previewed spot. Check the carried spot with `CanMove`, not `CanPlace`.

Defaults you can edit on the component:
- `PlotOptions`: Farmland starts at 3×3, AnimalPen at 4×4.
- `MinPlotSize` / `MaxPlotSize`: 1×1 to 12×12.
- `BuildingFootprints`: Barn 4×3, Feed trough 2×1, Sprinkler 1×1, Farmhand workstation 2×1 (#20). The barn, sprinkler, feed trough and workstation can all be placed (sprinklers and troughs: see `day-cycle-and-automation.md`). These are the agreed footprints (#32).

Blueprints are unlocks: confirming doesn't consume the item. The shop only sells each blueprint once the player has cleared enough land and earned enough (#50, see `storage-and-shop.md`).

## Plot borders (#8)

Every field and building foundation gets a thin edging just inside its edge, so two plots side by side read as two. Fields are edged in dark soil brown and foundations in stone grey. Pens already have their fences, so pastures get none. The edging follows its plot when the plot is placed, moved, removed or loaded.

It is placeholder art: the engine cube, stretched and tinted. Change it on the tile grid under **Grid | Borders**:

| Property | Meaning | Default |
| --- | --- | --- |
| `bShowPlotBorders` | Draws the edging at all. | On |
| `PlotBorderMesh` / `PlotBorderMaterial` | The mesh stretched along each edge, and its material (tinted through its `Color` parameter). | Engine `Cube`, `BasicShapeMaterial` |
| `FieldBorderColor` / `FoundationBorderColor` | The tint for each plot type. | Soil brown / stone grey |
| `PlotBorderWidth` / `PlotBorderHeight` | Size of the edging as a share of a tile. | 0.06 / 0.04 (about 19 × 13 cm on `Lvl_Main`) |
