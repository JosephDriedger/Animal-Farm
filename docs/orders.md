# Order board

The order board stands beside the shop stall. Press E at it to see what the townsfolk want. Each order asks for some of one thing the farm makes, by a set day, and pays well over the shop's price for it. New orders go up every morning, so there's always a goal for the day.

![The order board beside the shop](images/order-board.png)

![The order board panel](images/order-board-panel.png)

## How orders work

- **What they ask for.** Only things the farm can make now. Each item is tied to the shop item that has to be unlocked first (`OrderSources`):

  | Item | Unlocked by |
  | --- | --- |
  | Wheat | Wheat seeds |
  | Carrot | Carrot seeds |
  | Potato | Potato seeds |
  | Wool | Baby sheep crate |
  | Milk | Baby cow crate |
  | Flour | Mill blueprint |
  | Cheese | Cheese press blueprint |
  | Cloth | Loom blueprint |

- **How many at once.** At most 3 (`MaxOrders`), and never more than one per item. A new farm can only make wheat and wool, so it sees 2. The board fills up as the farm unlocks more.
- **How big.** An order aims at a shop value of $60, plus 5% of the money the farm has earned, up to $1,500, give or take 30%. The quantity is that value divided by the item's sell price.
- **What it pays.** 1.6 × what the shop would pay for the same items, rounded to $5. The reward counts as money earned, so orders help unlock more.
- **When it's due.** 2 to 4 days, counting the day it goes up. "Due today" turns red.
- **Who asks.** A name from `Customers`, with each open order going to someone different.

## Filling orders

Each row has a button that hands over as many of the item as the player is carrying, up to what's still wanted. An order can be filled a few at a time. The one that completes it pays the reward, and the order leaves the board. If the reward wouldn't fit in the wallet, nothing is handed over.

An order still open after its last day leaves the board the next morning and counts as missed. Whatever was already handed over for it is paid at the shop's price, so nothing is wasted.

The morning banner says how many new orders went up. The board in the world pins a paper note for each open order.

## Code

- `UFarmOrdersComponent` (`Public/Components/FarmOrdersComponent.h`) is on the player, beside the progress component. It posts orders on `OnNewDay` (`PostOrders(Day)`), takes deliveries (`Deliver`) and fires `OnOrdersChanged` and `OnOrdersPosted`. It is saved with the farm (save format 6, see `saving.md`).
- Orders are picked from a random stream seeded by `Seed` and the day, so a loaded farm's board is the one it left. A new farm gets a random seed.
- `AOrderBoard` (`Public/Interactable/OrderBoard.h`) is the board in the level: two fence posts, a fence panel and a plank from the farm pack, with engine cubes tinted like paper for the notes. E opens `UOrderBoardWidget`.
- Tests: `AnimalFarm.Orders.Board`. The UI gallery (`AnimalFarm.UI.Gallery`) renders the panel with sample orders.

## Screenshots

`Farm.Showcase <scene> [quit]` is a development-only console command that sets up a scene in a running game and saves screenshots to `Saved/Showcase/`. The `Orders` scene stands the player by the board, zooms in, saves `OrderBoard.png`, opens the board and saves `OrderBoardPanel.png`:

```powershell
& "C:/UE_5.8.0/Engine/Binaries/Win64/UnrealEditor.exe" "D:\Animal-Farm\AnimalFarm.uproject" /Game/Lvl_Main -game -windowed -ResX=1600 -ResY=900 -nosound '-ExecCmds=Farm.SetTime 10,Farm.Showcase Orders quit'
```
