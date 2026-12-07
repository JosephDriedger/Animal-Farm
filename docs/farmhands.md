# Farmhands (#20, stretch goal)

A **farmhand workstation** is a tool crate (a fork, shovel and hoe leaning on it). Put one next to a plot and its farmhands harvest whatever is ready there by themselves:

1. A farmhand waits by the workstation and looks for work about once a second.
2. When something on a plot next to the workstation is ready, the nearest idle farmhand walks to it. Two farmhands never go for the same thing.
3. They harvest it (the Farmer's pick-up animation plays) and carry it back.
4. The harvest goes into the workstation's storage. Press **E** on the workstation to open that storage and take it out.

If the storage is full, the farmhand waits beside it holding the harvest until there is room. If the player harvests the target first, or it leaves the plot, the farmhand gives up and goes back.

Right now farmhands harvest animal products (wool) in animal pens. Crops will work the same way once they exist (see below).

## Getting one

The **Farmhand Workstation Blueprint** ($250) is sold in the shop. Like the other building blueprints, owning it unlocks the workstation in build mode, with a 2×1 footprint.

The placement system (#29) doesn't spawn buildings yet. Until it does, drop `BP_FarmhandWorkstation` (`Content/_Main/Blueprints/NPC`) into a level next to a pen. The placement system should spawn that Blueprint for the `FarmhandWorkstationBlueprint` building.

## Settings

On `BP_FarmhandWorkstation` (`AFarmhandWorkstation`):

| Setting | Default | |
| --- | --- | --- |
| `FarmhandCount` | 1 | Farmhands that work here, spawned in front of the crate at the start of play |
| `AdjacentDistance` | 200 (two tiles) | How far a plot can be from the workstation and still count as next to it |
| `FarmhandClass` | `AFarmhand` | Swap in a Blueprint to restyle farmhands |
| `Storage` | 30 slots | Where the harvest goes |

Removing the workstation removes its farmhands.

On a farmhand (`AFarmhand`): `WalkSpeed` (220), `HarvestReach` (110), `HarvestTime` (1 s), `LookInterval` (1 s), `GiveUpTime` (20 s), and `HarvestAnimation`.

Farmhands walk in a straight line, like the animals, because pen fences have no collision. If the level gets obstacles between plots and the workstation, they will need the navmesh.

## Look

Farmhands are the same cubic **Animated Farmer** as the player and the shopkeeper, without the hat so they read apart. They use the player's `ABP_Farmer` for walking and idling. The workstation is built from the Stylized Farm Objects pack (`Crate`, `Fork`, `Shovel`, `Hoe` in `Environment/FarmProps`). Both packs are free (see the README credits).

## Making something harvestable (for crops, #35)

Farmhands work with anything that implements `IFarmHarvestable` (`Interactable/FarmHarvestable.h`):

| Function | Return |
| --- | --- |
| `IsReadyToHarvest()` | True when harvesting now would give something |
| `HarvestInto(Inventory)` | Puts the harvest into the inventory; false (changing nothing) if not ready or no room |
| `GetHarvestPlot()` | The plot it grows in (the farmland plot actor). Farmhands only work plots next to their workstation. |

`AFarmAnimal` implements it with its product and its pen. A crop actor that implements it (in C++ or Blueprint) is picked up by farmhands with no other changes. It should give the same result as the player's Harvest through `IFarmToolTarget`.

## Tests

`AnimalFarm.Farmhands` covers:
- adjacency;
- claiming (two farmhands, one ready animal);
- ignoring pens too far away;
- harvesting and delivering;
- giving up when the player harvests first;
- waiting while the storage is full;
- removal with the workstation;
- the farmhand's mesh and animations, and the shop item and build footprint.
