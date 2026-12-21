# Player inventory

Press **I** to open the inventory. The player has 24 slots: the **hotbar** (slots 1-8, the bar along the bottom of the screen) and the **bag** (two rows of 8 above it). The panel shows the bag on top and the hotbar row underneath, numbered like the bar on screen. Only hotbar items can be held: press **1-8**, turn the **mouse wheel** (down for the next item, up for the previous) or click the bar on screen. The held slot is green. The first pickup selects a slot automatically when nothing is held.

![The inventory panel](images/inventory-panel.png)

Arranging the inventory works like most sandbox games:

| Input | Action |
| --- | --- |
| Click a stack | Pick it up. It follows the pointer and the slot shows what is left. |
| Click while carrying | Put it down: into an empty slot, onto the same item (up to its stack size), or swap it with a different item |
| Click where it came from, or between slots | Put it back |
| Right-click a stack | Pick up the bigger half |
| Right-click while carrying | Put one down |
| Shift-click | Quick move: hotbar to bag, or bag to the first free hotbar slot (topping up matching stacks first) |
| **1-8** over a slot | Swap it with that hotbar slot |
| **G** | Drop one from the slot under the pointer, or from the hand |
| **I** / **Esc** | Close |

![Half a stack of wood carried over the hotbar](images/inventory-carry.png)

A carried stack is only marked; it stays in its slot until it is put down, so closing the panel mid-move loses nothing. Moving the held stack whole, or swapping it, keeps it in the player's hand. Tooltips are hidden while carrying so they don't cover the stack. The layout is saved: each stack goes back into its own slot when the farm loads (save format 8; older saves fill from slot 1).

Storage panels (chests, buildings) keep their own controls: click moves a stack between the player and the storage, Shift-click moves one.

The native panel displays every slot, its icon, name, and quantity, and updates after changes. It needs no new widget Blueprint. Dropped items use a visible cube with physics as a placeholder; change the component's `PickupClass` to an `AItemPickup` Blueprint to supply final visuals. Interact with a pickup through the existing player interaction action. A full inventory leaves it in the world; a partial pickup leaves the unaccepted quantity there.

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
| `MoveSlot(From, To, Quantity)` | Moves up to Quantity units into an empty slot or onto the same item, or swaps with a different item when the whole stack moves. Returns units moved. The held stack keeps its selection when it moves whole. |
| `QuickMove(Index)` | Hotbar to bag or bag to hotbar, matching stacks first. Returns units moved. |
| `SwapWithHotbar(Index, HotbarIndex)` | Swaps any slot with a hotbar slot. |
| `AddItemsToSlot(Index, Item, Quantity)` | Adds into one slot only (empty or same item). Returns accepted units. Used when loading. |
| `SetCapacity(Slots)` | Sets the slot count before the slots are made (constructor or before the first add). The player sets 24. |
| `SelectSlot(Index)` / `ClearSelection()` | Select an occupied slot or hold nothing. Invalid/empty selection fails without changing the previous selection. |
| `GetHeldItem()` / `GetSelectedSlot()` | Definition and stable slot index; null / -1 when nothing is held. |
| `ConsumeHeldItem(Quantity=1)` | Atomic removal from the selected slot. |
| `DropItem(Index, Quantity=1)` / `DropHeldItem(Quantity=1)` | Returns a spawned pickup on success. Invalid quantities, missing world/class, and failed spawn leave contents unchanged. |
| `OnInventoryUpdated` | Broadcast after a successful quantity change. Re-read slot/quantity values. |
| `OnHeldItemChanged(Index, Item, Quantity)` | Broadcast on selection changes and inventory mutations with the current held state. |

Use the canonical asset returned by `DA_ItemCatalog::FindItem(ItemID)`. Stacks compare asset identity; distinct definitions do not merge merely because their display names match. Read metadata through `GetItemData()`, which resolves table-backed farm definitions. Capacity is the number of slots (20 by default; the player has 24), not the number of units. Configure it in the component defaults before play. Every stack respects `MaxStackSize`; tools and crates use one slot per unit. Invalid definitions, null items, nonpositive quantities, and stack limits below one are rejected. Do not change capacity or stack limits during a running session.

Slots never compact after removal, so consuming an earlier slot does not move the held tool. Exhausting the selected stack clears selection. `GetItems()` remains a legacy expanded list with one reference per unit; new views should use `GetSlots()`. The serialized `Items` property remains as a starting-items list on existing Blueprints and is imported at BeginPlay; it is not the live inventory. This component is currently local gameplay state; persistence and replication are separate systems.

For a tile action, obtain `GetHeldItem()`, inspect `GetItemData().ItemID` / `ItemType`, and validate the tile and quantity before changing either system. A successful seed placement can call `ConsumeHeldItem(1)` and then apply its tile change; tools can perform their action without consumption. Listen to the player's `OnHeldItemUseRequested` to route the existing use action to these handlers. Use `OnHeldItemChanged` to attach a held mesh or change an animation. No tile implementation exists in this repository yet; these functions and events provide its integration contract, while growth, tool effects, and animal spawning remain in their own systems.

## Verification

Build `AnimalFarmEditor`, then run:

```powershell
& '<Engine>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' '<Project>/AnimalFarm.uproject' '-ExecCmds=Automation RunTests AnimalFarm.Inventory' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=<Project>/Saved/Automation/Inventory' -unattended -nullrhi -nosplash
```

The automation tests cover stack splitting and capacity, partial additions, atomic removals, invalid input, selection stability, drop/pickup conservation, partial world pickups, saved catalog stack limits, clickable inventory slots, moving, splitting, swapping and quick-moving stacks, the held item following its stack, and the layout surviving a save (`AnimalFarm.Inventory.*`). `Farm.Showcase Inventory [quit]` saves the two screenshots above to `Saved/Showcase/`. For a play check, place an `ItemPickup`, assign a catalog item and quantity, then interact, open the panel, select a stack, drop a unit, and recover it. Repeat with a full inventory.

For a rendered panel image, replace `-nullrhi` with `-RenderOffscreen -InventoryScreenshot`; the catalog/view test exports `Saved/Automation/InventoryWidget.png`. Run `Scripts/validate-inventory-blueprints.py` using the PythonScript commandlet (as in the item-asset documentation) to compile the player, controller, game-mode, and HUD Blueprints in memory and check that the I/G controls do not conflict with their existing mapping contexts.
