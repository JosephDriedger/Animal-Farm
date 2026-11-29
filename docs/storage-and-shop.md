# Money, storage and shop rules

## Money (`UCurrencyComponent`)

`APlayerCharacter::CurrencyComponent` holds the player's whole-unit money (`StartingMoney`, default 100, applied at BeginPlay). `AddMoney` and `TrySpend` accept positive amounts only and fail without change when funds are short or the total would pass `MAX_int32`. `CanAfford` / `CanReceive` run the same checks without changing anything. `OnMoneyChanged(NewTotal)` fires after every successful change, so HUD and shop UI can bind to it.

## Storage (#46)

`UStorageComponent` is an `UInventoryComponent` with its own `Capacity` (30 by default) and a `StorageName`. It uses the same slot and stack rules as the player inventory. To give a building storage:

- place or subclass `AStorageContainer` (cube placeholder mesh + storage component), or
- add a `UStorageComponent` to the building Blueprint and call `APlayerCharacter::OpenStorage(Storage)` from its interaction.

Interacting opens the storage panel: player inventory on the left, storage on the right. Click a stack to move it to the other side; Shift-click moves one unit. Esc or I closes it. If the other side is full, the units that don't fit stay where they are.

Gameplay code can move items directly with `UInventoryComponent::TransferTo(Target, SlotIndex, Quantity)`. It returns the number of units moved. `GetAddableQuantity(Item)` reports how many units would fit right now.

## Buying and selling (#48)

Add a `UShopComponent` to the shop actor. Prices always come from the item's `DT_Items` row (`GetItemData().BuyPrice` / `SellPrice`); totals are computed in `int64`.

| Setting | Default |
| --- | --- |
| `Stock` | Empty: sell every `Catalog` item of a buyable type |
| `Catalog` | Assign `DA_ItemCatalog` |
| `BuyableTypes` | Seed, AnimalCrate (baby animals), BuildingMaterial, BuildingBlueprint |
| `SellableTypes` | Crop, GrownAnimal, AnimalProduct |

`Buy(Inventory, Wallet, Item, Quantity)` and `Sell(...)` return an `EShopResult`. Each transaction is checked completely before anything changes, so a failure leaves money and inventory untouched:

- **Buy** requires the item to be stocked and of a buyable type, enough money, and space for the full quantity (no partial purchases). Items with price 0 are free.
- **Sell** requires a sellable type, enough units owned, and room in the wallet.

`CanBuy` / `CanSell` return the same result without side effects, so the shop UI (#49) can use them to disable buttons. `GetBuyableItems()` lists the buy tab. `OnTransaction` fires after each successful trade. Blueprint progression gating is a separate task (#50).

## Verification

Build `AnimalFarmEditor`, then run the automation tests as in `docs/inventory.md` with `AnimalFarm.Economy+AnimalFarm.Storage+AnimalFarm.Inventory`. The new tests cover wallet limits, transfers (partial, full target, invalid input), storage panel clicks, buy/sell validation and atomicity, and buying and selling at catalog prices.

## Shop screen (#49)

Interacting with an `AShopStall` (a counter that uses `DA_ItemCatalog` by default) opens the shop screen. If the stall's `Shopkeeper` is set, it goes through the shopkeeper instead (see [shopkeeper.md](shopkeeper.md)). Any other actor with a `UShopComponent` can open it with `APlayerCharacter::OpenShop(Shop)`.

- **Buy** tab: everything the shop sells, with price each and how many you own. "Buy 1" and "Buy 10" (or up to the stack size) are disabled when you can't afford them or don't have room.
- **Sell** tab: crops, grown animals and animal products you're carrying, with "Sell 1" and "Sell all".
- The money total in the header updates as soon as a trade succeeds. A status line says what was bought or sold, or why a trade failed. Esc or I closes the screen.
