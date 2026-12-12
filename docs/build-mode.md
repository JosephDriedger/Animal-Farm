# Build mode (#51)

Press **B** to open the build panel on the right of the screen. The player can still walk around while it's open, so they can move the preview into place.

1. **Choose** a plot or building. Farmland and animal pens are always available. Each building blueprint item in the player's inventory (bought at the shop) unlocks that building.
2. **Size** plots with Width +/− and Length +/− (1×1 up to 12×12 tiles). Buildings use a fixed footprint.
3. **Confirm** (button or Enter) places it once the spot is valid; you can then pick the next thing to build. **Cancel** (button or Esc) goes back to the list. B, or Esc from the list, closes build mode.

## Contract with the placement system (#27–#29)

`UBuildModeComponent` (`APlayerCharacter::BuildModeComponent`) holds the state and never touches the world. The placement code binds to its events:

| Event / call | Placement system should |
| --- | --- |
| `OnPreviewChanged(Option, Size)` | Show or resize the preview for `Option.ID` with a `Size` footprint (in tiles). Fires on selection and on every resize. |
| `SetPlacementValidity(bValid, Reason)` | Call whenever the preview moves or is resized. `Reason` is shown in red when the spot is invalid (e.g. "Tiles are overgrown"). After a resize nothing counts as valid until this is called again. |
| `OnConfirmed(Option, Size)` | Place the plot or building at the previewed spot. Only fires while the placement is valid. |
| `OnCancelled` | Hide the preview. Also fires when build mode closes in the middle of a placement. |
| `OnStateChanged(State)` | `Inactive` / `Selecting` / `Placing`. Hide the preview whenever the state isn't `Placing`. |

`FBuildOption` contains `ID` (`Farmland`, `AnimalPen`, or the blueprint's item ID such as `BarnBlueprint`), `DisplayName`, `bIsPlot`, `Size`, and `Blueprint` (the unlocking item, or null for plots).

Defaults you can edit on the component:
- `PlotOptions`: Farmland starts at 3×3, AnimalPen at 4×4.
- `MinPlotSize` / `MaxPlotSize`: 1×1 to 12×12.
- `BuildingFootprints`: Barn 4×3, Feed trough 2×1, Sprinkler 1×1, Farmhand workstation 2×1 (#20). The barn, sprinkler, feed trough and workstation can all be placed (sprinklers and troughs: see `day-cycle-and-automation.md`). These are provisional until the placement rules (#32) are agreed.

Blueprints are unlocks: confirming doesn't consume the item. The shop only sells each blueprint once the player has cleared enough land and earned enough (#50, see `storage-and-shop.md`).
