# Money, storage and shop rules

## Money (`UCurrencyComponent`)

`APlayerCharacter::CurrencyComponent` holds the player's whole-unit money (`StartingMoney`, default 100, applied at BeginPlay). `AddMoney` and `TrySpend` accept positive amounts only and fail without change when funds are short or the total would pass `MAX_int32`. `CanAfford` / `CanReceive` run the same checks without changing anything. `OnMoneyChanged(NewTotal)` fires after every successful change, so HUD and shop UI can bind to it.

## Storage (#46)

`UStorageComponent` is an `UInventoryComponent` with its own `Capacity` (30 by default) and a `StorageName`. It uses the same slot and stack rules as the player inventory. To give a building storage:

- place or subclass `AStorageContainer` (cube placeholder mesh + storage component), or
- add a `UStorageComponent` to the building Blueprint and call `APlayerCharacter::OpenStorage(Storage)` from its interaction.

The barn (`BarnBlueprint`, 4 × 3) is an `AStorageContainer` with 30 slots. The warehouse (`WarehouseBlueprint`, 5 × 4) is `AWarehouse`, a subclass with 60 slots: a plank deck with crate piles, built from the farm-props pack. It unlocks later and costs more, for a farm that has outgrown its barn. Owners set a storage's size in their constructor with `UStorageComponent::SetDefaultCapacity`.

Interacting opens the storage panel: player inventory on the left, storage on the right. Click a stack to move it to the other side; Shift-click moves one unit. Esc or I closes it. If the other side is full, the units that don't fit stay where they are.

Gameplay code can move items directly with `UInventoryComponent::TransferTo(Target, SlotIndex, Quantity)`. It returns the number of units moved. `GetAddableQuantity(Item)` reports how many units would fit right now.

## Buying and selling (#48)

Add a `UShopComponent` to the shop actor. Prices always come from the item's `DT_Items` row (`GetItemData().BuyPrice` / `SellPrice`); totals are computed in `int64`.

| Setting | Default |
| --- | --- |
| `Stock` | Empty: sell every `Catalog` item of a buyable type |
| `Catalog` | Assign `DA_ItemCatalog` |
| `BuyableTypes` | Seed, AnimalCrate (baby animals), BuildingMaterial, BuildingBlueprint |
| `SellableTypes` | Crop, GrownAnimal (an adult taken from its pen, see `animals.md`), AnimalProduct, Goods |

`Buy(Inventory, Wallet, Item, Quantity)` and `Sell(...)` return an `EShopResult`. Each transaction is checked completely before anything changes, so a failure leaves money and inventory untouched:

- **Buy** requires the item to be stocked and of a buyable type, unlocked for the buyer (see below), enough money, and space for the full quantity (no partial purchases). Items with price 0 are free.
- **Sell** requires a sellable type, enough units owned, and room in the wallet.

`CanBuy` / `CanSell` return the same result without side effects, so the shop UI (#49) can use them to disable buttons. `GetBuyableItems()` lists the buy tab. `OnTransaction` fires after each successful trade.

## Shipping cart

`AShippingCart` (`ShippingCartBlueprint`, 2 × 1, 12 slots) sells for the player overnight. Put crops, grown animals, animal products or goods in it (E opens it like any storage). At the start of each day it sells everything the shop buys, at the shop's prices: the money goes into the player's wallet and counts towards money earned for unlocks. Anything the shop won't buy, like seeds, stays in the cart.

The day banner says what was sold, e.g. "The shipping cart sold 7 items for $114", next to the autosave line. Several carts add up into one line. Code can call `Ship(Seller)` directly, read `GetPendingShipment()` for what it would pay, and listen to `AShippingCart::OnShipped`.

The model is a farm-props crate for the box and a plank for the handle, with engine cylinders stained dark for wheels.

## Mill

`AMill` (`MillBlueprint`, 2 × 2, 8 slots) is the farm's first processing step. Put wheat in it (E opens it). At the start of each day it grinds two wheat into one flour, up to 10 flour a day; an odd wheat waits for tomorrow. The flour stays in the mill until taken out. Flour sells for $30, more than the $24 the two wheat would fetch, so milling pays for the walk.

Flour has the item type `Goods`: things a building makes, which the shop and the shipping cart buy but animals don't eat.

The model is farm-props pieces: a flat stone footing, a crate stood up as the mill house, and four planks as sails, which turn while there's wheat to grind.

## Cheese press

`ACheesePress` (`CheesePressBlueprint`, 1 × 1, 6 slots) is what the cows' milk is for. Put milk in it (E opens it). At the start of each day it presses three milk into one cheese, up to 5 cheese a day; leftover milk waits for tomorrow. Cheese is goods and sells for $110, more than the $90 the three milk would fetch.

The model is farm-props pieces: a crate as the vat, two fence posts and a plank as the frame, and a flat stone as the weight, which lifts and drops while there's milk to press.

## Loom

`ALoom` (`LoomBlueprint`, 2 × 1, 6 slots) is what the sheep's wool is for. Put wool in it (E opens it). At the start of each day it weaves two wool into one cloth, up to 6 cloth a day; an odd wool waits for tomorrow. Cloth is goods and sells for $40, more than the $30 the two wool would fetch.

The model is farm-props pieces: four fence posts and two long planks as the frame, a plank laid flat between them as the warp, and a small crate as the shuttle, which runs back and forth across the warp while there's wool to weave.

## Processing buildings

The mill, the cheese press and the loom share `AProcessingBuilding` (`Public/Buildings/ProcessingBuilding.h`). It holds the storage, the recipes (`Recipes`, a list of `FProcessingRecipe`: so many of one item ID make so many of another), `MaxOutputPerDay` and the item catalog. It runs `Process()` at the start of each day and opens its storage when the player presses E. `HasWork()` says whether a recipe could run now; the mill turns its sails, the press works its weight and the loom runs its shuttle on it. A new processing building only needs its model and its recipes.

## Progression gating (#50)

Building blueprints unlock as the farm grows. Each `DT_Items` row has two requirements, and the shop sells the item only once the player has met both:

| Column | Meaning |
| --- | --- |
| `UnlockTilesCleared` | Tiles of land the player has cleared with the hoe |
| `UnlockMoneyEarned` | Money earned from selling to the shop, in total. Spending never lowers it. |

Zero means no requirement. Only the blueprints, the newer seeds and the cow crate have one:

| Blueprint | Tiles cleared | Money earned |
| --- | --- | --- |
| Sprinkler | 12 | 0 |
| Feed trough | 0 | $100 |
| Barn | 25 | $300 |
| Shipping cart | 0 | $150 |
| Loom | 0 | $200 |
| Mill | 40 | $500 |
| Cheese press | 0 | $400 |
| Warehouse | 60 | $1,000 |

Seeds and crates unlock the same way: carrot seeds after 10 tiles cleared, potato seeds after $80 earned (see `crops.md`), and the baby cow crate ($150) after $250 earned (see `animals.md`).

These are first guesses for the balance pass (#61).

The counts live in `UFarmProgressComponent` on the player (`APlayerCharacter::ProgressComponent`):
- Clearing a tile adds one.
- `UShopComponent::Sell` adds the sale total.
- Save slots store and restore both.

Systems that clear land another way should call `UFarmProgressComponent::ReportTilesCleared(Player)`.

`CanBuy` and `Buy` return `Locked` while a requirement is unmet. A buyer with no progress component is never locked out. On the shop screen a locked row keeps its price but says what is missing, e.g. "Locked: Clear 6 more tiles and earn $120 more", and its buy buttons are disabled. The row updates as soon as the player makes progress.

## Verification

Build `AnimalFarmEditor`, then run the automation tests as in `docs/inventory.md` with `AnimalFarm.Economy+AnimalFarm.Storage+AnimalFarm.Inventory+AnimalFarm.Progression`. The tests cover wallet limits, transfers (partial, full target, invalid input), storage panel clicks, buy/sell validation and atomicity, buying and selling at catalog prices, and blueprint unlocks (progress counting, locked buys, saving progress, and the gated catalog rows).

## Shop screen (#49)

Interacting with an `AShopStall` (a counter that uses `DA_ItemCatalog` by default) opens the shop screen. If the stall's `Shopkeeper` is set, it goes through the shopkeeper instead (see [shopkeeper.md](shopkeeper.md)). Any other actor with a `UShopComponent` can open it with `APlayerCharacter::OpenShop(Shop)`.

- **Buy** tab: everything the shop sells, with price each and how many you own. "Buy 1" and "Buy 10" (or up to the stack size) are disabled when you can't afford them or don't have room.
- **Sell** tab: crops, grown animals and animal products you're carrying, with "Sell 1" and "Sell All".
- The money total in the header updates as soon as a trade succeeds. A status line says what was bought or sold, or why a trade failed. Esc or I closes the screen.
