# Player inventory

Press **I** to open the inventory. Click an occupied slot to hold that stack; the selected slot is green and labelled Held. Press **G** to drop one held unit, including while the panel is open. Press **I** or **Esc** to close. The existing use-item action now uses the selected item: potions consume one unit and restore energy. Farm items emit `OnHeldItemUseRequested` for their gameplay handler. The first pickup selects a slot automatically when nothing is held.

The native panel displays every slot, its icon, name, and quantity, and updates after changes. It needs no new widget Blueprint. Existing two-slot relic/potion HUD widgets still show aggregate quantities. Dropped items use a visible cube with physics as a placeholder; change the component's `PickupClass` to an `AItemPickup` Blueprint to supply final visuals. Interact with a pickup through the existing player interaction action. A full inventory leaves it in the world; a partial pickup leaves the unaccepted quantity there.

## Shared player/tile interface

`APlayerCharacter::InventoryComponent` is the entry point. All operations below are Blueprint-callable; `FInventoryStack` exposes an item definition and quantity as read-only values.

| Operation | Contract |
| --- | --- |
| `AddItems(Item, Quantity)` | Returns accepted units, from zero to the requested quantity. Fill existing stacks first, then empty slots. The caller keeps the remainder. |
| `AddItem(Item)` | Compatibility wrapper: true only when one unit was accepted. |
| `GetSlots()` / `GetSlot(Index)` | Fixed slot view; empty slots contain null/zero. Invalid indices return an empty value. |
| `GetQuantity(Item)` | Total units across all stacks for this canonical asset. |
| `RemoveItems(Item, Quantity)` | Atomic across stacks. False leaves the inventory unchanged. |
| `RemoveFromSlot(Index, Quantity)` | Atomic within a single stack. Never takes units from adjacent stacks. |
| `SelectSlot(Index)` / `ClearSelection()` | Select an occupied slot or hold nothing. Invalid/empty selection fails without changing the previous selection. |
| `GetHeldItem()` / `GetSelectedSlot()` | Definition and stable slot index; null / -1 when nothing is held. |
| `ConsumeHeldItem(Quantity=1)` | Atomic removal from the selected slot. |
| `DropItem(Index, Quantity=1)` / `DropHeldItem(Quantity=1)` | Returns a spawned pickup on success. Invalid quantities, missing world/class, and failed spawn leave contents unchanged. |
| `OnInventoryUpdated` | Broadcast after a successful quantity change. Re-read slot/quantity values. |
| `OnHeldItemChanged(Index, Item, Quantity)` | Broadcast on selection changes and inventory mutations with the current held state. |

Use the canonical asset returned by `DA_ItemCatalog::FindItem(ItemID)`. Stacks compare asset identity; distinct definitions do not merge merely because their display names match. Read metadata through `GetItemData()`, which resolves table-backed farm definitions. Capacity is the number of slots (20 by default), not the number of units. Configure it in the component defaults before play. Every stack respects `MaxStackSize`; tools and crates use one slot per unit. Invalid definitions, null items, nonpositive quantities, and stack limits below one are rejected. Do not change capacity or stack limits during a running session.

Slots never compact after removal, so consuming an earlier slot does not move the held tool. Exhausting the selected stack clears selection. `GetItems()` remains a legacy expanded list with one reference per unit; new views should use `GetSlots()`. The serialized `Items` property remains as a starting-items list on existing Blueprints and is imported at BeginPlay; it is not the live inventory. This component is currently local gameplay state; persistence and replication are separate systems.

For a tile action, obtain `GetHeldItem()`, inspect `GetItemData().ItemID` / `ItemType`, and validate the tile and quantity before changing either system. A successful seed placement can call `ConsumeHeldItem(1)` and then apply its tile change; tools can perform their action without consumption. Listen to the player's `OnHeldItemUseRequested` to route the existing use action to these handlers. Use `OnHeldItemChanged` to attach a held mesh or change an animation. No tile implementation exists in this repository yet; these functions and events provide its integration contract, while growth, tool effects, and animal spawning remain in their own systems.

Crates grant one unit per interaction and decrement `LootCount` only on success. Safes remove their loot mesh only after a successful addition. Both preserve uncollected loot when the inventory is full.

## Verification

Build `AnimalFarmEditor`, then run:

```powershell
& '<Engine>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' '<Project>/AnimalFarm.uproject' '-ExecCmds=Automation RunTests AnimalFarm.Inventory' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=<Project>/Saved/Automation/Inventory' -unattended -nullrhi -nosplash
```

The five automation tests cover stack splitting and capacity, partial additions, atomic removals, invalid input, selection stability, drop/pickup conservation, partial world pickups, crate/safe loot preservation, saved catalog stack limits, and clickable inventory slots. For a play check, place an `ItemPickup`, assign a catalog item and quantity, then interact, open the panel, select a stack, drop a unit, and recover it. Repeat with a full inventory. Select an energy potion and use it to check that only its selected stack is consumed.

For a rendered panel image, replace `-nullrhi` with `-RenderOffscreen -InventoryScreenshot`; the catalog/view test exports `Saved/Automation/InventoryWidget.png`. Run `Scripts/validate-inventory-blueprints.py` using the PythonScript commandlet (as in the item-asset documentation) to compile the seven existing player, controller, game-mode, loot, and HUD Blueprints in memory and check that the I/G controls do not conflict with their existing mapping contexts.
