# Milestones and ranks

Milestones are long-term goals. Each one pays a reward when it's reached, and reaching enough of them earns the farm a new rank. Press J to open the farm journal, which shows the rank and how close each next milestone is.

![A milestone banner](images/milestone-banner.png)

![The farm journal](images/farm-journal.png)

## Milestones

Each kind of goal has a ladder of milestones, easiest first. 29 in all:

| Kind | Counts | Milestones (target, reward) |
| --- | --- | --- |
| Crops | Crops harvested, by the player or a farmhand | Green Thumb (10, $50), Field Hand (50, $150), Bumper Crop (250, $500), Breadbasket (1,000, $1,500) |
| Animals | Wool and milk collected | Animal Friend (5, $50), Good Shepherd (25, $150), Full Pail (100, $500), Herd Keeper (400, $1,500) |
| Workshop | Flour, cheese and cloth made overnight | Tinkerer (5, $75), Artisan (30, $250), Busy Workshop (120, $750), Cottage Industry (500, $2,000) |
| Orders | Orders filled at the order board | Good Neighbour (1, $50), Reliable Supplier (10, $200), Town Favourite (30, $600), Pillar of the Village (100, $2,000) |
| Earnings | Money earned (as for shop unlocks) | Pocket Money ($500, $50), Making a Living ($5,000, $250), Prosperous ($25,000, $1,000), Farm Tycoon ($100,000, $3,000) |
| Land | Tiles of land cleared | Breaking Ground (25, $50), Homestead (100, $200), Wide Acres (300, $600) |
| Buildings | Buildings placed (not farmland) | Builder (1, $50), Carpenter (5, $200), Farmstead (15, $750) |
| Days | Whole days farmed | First Week (7, $100), Seasoned (28, $400), Old Hand (100, $1,500) |

Rewards go straight into the wallet and don't count as money earned. A reward that wouldn't fit in the wallet is held and paid as soon as it fits.

## Ranks

| Rank | Milestones |
| --- | --- |
| Greenhorn | 0 |
| Hobby Farmer | 3 |
| Smallholder | 7 |
| Farmer | 12 |
| Rancher | 17 |
| Master Farmer | 23 |
| Legend of the Valley | all 29 |

## Banners

Reaching a milestone shows a banner with its name, goal and reward. A new rank gets a banner of its own. Banners wait their turn: several reached at once show one after another, and none cuts the day banner short.

## The journal

The journal (J, or J or Esc to close) shows the rank, a meter toward the next one, and a row for each kind of milestone:

- a medal: how many of its milestones are reached, bronze, silver or gold as it climbs, and green when all are done
- the next milestone's name and goal, with a meter toward it
- what it pays

## Code

- `UFarmMilestonesComponent` (`Public/Components/FarmMilestonesComponent.h`) is on the player. The milestones and ranks are its defaults (`Milestones`, `Ranks`).
- Money earned, tiles cleared, orders filled and days are read from the progress component, the orders component and the day cycle. Crops, animal goods, made goods and buildings are counted by the component itself, reported from anywhere with `UFarmMilestonesComponent::Report(WorldContext, Stat, Amount)`:
  - `ATileGrid::HarvestAt`
  - `AFarmAnimal::CollectProduct`
  - `AProcessingBuilding::Process`
  - `AGridPlacement::Place` (not when a save restores buildings)
- It checks for newly reached milestones whenever a count changes and each morning, and fires `OnMilestoneReached`, `OnRankReached` and `OnMilestonesChanged`.
- Saved with the farm (save format 7, see `saving.md`). While a save loads, the component is quiet, so nothing it had already reached pays or shows a banner again. A farm saved before milestones existed quietly reaches whatever it already meets.
- `UFarmJournalWidget` is the journal. The UI gallery renders it with a sample farm.
- Tests: `AnimalFarm.Milestones.Ranks`.
- Screenshots: `Farm.Showcase Milestones quit` (see `orders.md`) saves a milestone banner, a rank-up banner and the journal to `Saved/Showcase/`.
