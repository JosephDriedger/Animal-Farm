# Cross-system interfaces (#4)

Placement (tiles, plots and buildings), interaction (the player) and inventory (items) are built by different people. This page lists what each system promises the others. Change a signature here only after all three members agree, and update this page in the same PR.

## Who owns what

| System | Owner | Issues | Entry point |
| --- | --- | --- | --- |
| Placement | Quinn | #23–#32 | `IFarmPlacement` (`Source/AnimalFarm/Public/Placement/FarmPlacement.h`) |
| Interaction and tools | Jeffrey, Joseph | #9–#13 | `IInteractable`, `IFarmToolTarget` (`Source/AnimalFarm/Public/Interactable/`) |
| Inventory and items | Joseph | #42, #43 | `UInventoryComponent`, `UItemDataAsset`, `DA_ItemCatalog` |

## Placement: `IFarmPlacement`

The rest of the game only talks to the farm's ground through this interface. Get it with `FarmPlacement::Find(World)`, which returns the first actor in the level that implements it.

Cells are 2D ground tiles (`FIntPoint`). A footprint is its lowest corner (`Origin`) plus its `Size` in tiles, the same `Size` that build mode sends.

| Call | Promise |
| --- | --- |
| `GetCellSize()` | Tile side length in cm. |
| `WorldToCell(Location)` / `CellToWorld(Cell)` | Convert between world space and tiles. `CellToWorld` is the centre of the tile's top surface. |
| `GetTileState(Cell)` | `None` (off the farm), `Overgrown` or `Cleared`. |
| `ClearTile(Cell, ByWhom)` | Clears an overgrown tile and drops its materials (#25). False if it wasn't overgrown. |
| `CanPlace(Option, Origin, Size, OutReason)` | True if every tile is cleared and free (#24, #26, #32). Otherwise `OutReason` is shown to the player. |
| `Place(Option, Origin, Size)` | Spawns the plot or building and returns it, or null (#28, #29). An `AnimalPen` comes back as `AAnimalPen` sized with `SetHalfSize`. |
| `GetOccupant(Cell)` | The plot or building on that tile, or null. |
| `Remove(Placed)` | Removes something `Place` returned and frees its tiles (#31). |

Helpers: `FarmPlacement::OriginFor(Placement, Location, Size)` gives the footprint centred nearest a point (for the preview under the cursor or in front of the player). `FarmPlacement::FootprintCentre` gives a footprint's centre in world space.

### Stub

`AFarmPlacementStub` implements the interface with no real tiles: a square of cleared tiles around the actor (`HalfExtent`), a set of `Overgrown` tiles, occupancy tracking, and `PlacedClasses` (option ID → actor class; `AnimalPen` → `AAnimalPen` by default). Drop it in a level to try build mode, pens and animals before the tile grid is ready. `Tests/PlacementTests.cpp` checks the contract against it, and should pass against the real implementation too.

### For the tile grid (Quinn)

1. Make `ATileGrid` (or whatever owns the farm's tiles) inherit `IFarmPlacement` and implement each call.
2. Remove `AFarmPlacementStub` from any level that has the real grid, so `Find` returns the grid.
3. Bind build mode's events (see [build-mode.md](build-mode.md)): on `OnPreviewChanged` and when the preview moves, call `CanPlace` and pass the result to `SetPlacementValidity`; on `OnConfirmed`, call `Place`.

## Interaction and tools

- **`IInteractable::Interact(Interactor, HitComponent)`**: pressing **E** on an actor. Used by storage, the shop stall, pickups and the shopkeeper. See [player.md](player.md).
- **`IFarmToolTarget::ApplyFarmTool(Action, User, Item)`**: using the held item on whatever is in front of the player. `FarmTools::ActionForItem` maps the held item to an `EFarmToolAction`. Return false when the action doesn't apply. The player uses up one item after a successful `Plant`, `Feed` or `PlaceAnimal`, so the target must not.
- **Plots and crops (#35)** implement `IFarmToolTarget` for `Plant`, `Water` and `Harvest`. **Animals and pens** already do for `Feed`, `Harvest` and `PlaceAnimal` (see [animals.md](animals.md)).
- **Clearing land** is the exception: tiles don't implement `IFarmToolTarget`. Today the hoe removes the top block from `ATileGrid` in front of the player (`ClearFacingTile`). Once the grid implements `IFarmPlacement`, that call should become `ClearTile`.

## Inventory and items

- **`APlayerCharacter::InventoryComponent`**: add, remove, select, hold, consume and drop. The full contract is in [inventory.md](inventory.md).
- **Items** are `UItemDataAsset`s. Look them up by ID with `DA_ItemCatalog::FindItem(ItemID)`. The data comes from the item table ([item-data.md](item-data.md)).
- **Money**: `UCurrencyComponent` (`AddMoney`, `TrySpend`, `CanAfford`, `GetMoney`, `OnMoneyChanged`).

## Events other systems hook into

| Event | Fired by | For |
| --- | --- | --- |
| `UBuildModeComponent::OnPreviewChanged` / `OnConfirmed` / `OnCancelled` | Build mode | Placement preview and placing (#27–#29) |
| `AFarmAnimal::OnFed` / `OnStageChanged` | Animals | Animal growth (#36), saving (#40) |
| `AFarmAnimal::AdvanceDayForAll(World)` | Called by the day cycle | Day/night cycle (#37) |
| `UInventoryComponent::OnInventoryUpdated` / `OnHeldItemChanged` | Inventory | HUD, held-item mesh, saving (#40) |
| `UCurrencyComponent::OnMoneyChanged` | Money | HUD, saving (#40) |
