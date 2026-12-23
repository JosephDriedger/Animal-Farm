# Farmhands (#20, stretch goal)

A **farmhand workstation** is a tool crate (a fork, shovel and hoe leaning on it). Put one next to a plot and its farmhands harvest whatever is ready there by themselves:

1. A farmhand waits by the workstation and looks for work about once a second.
2. When something on a plot next to the workstation is ready, the nearest idle farmhand walks to it. Two farmhands never go for the same thing.
3. They harvest it (the Farmer's pick-up animation plays) and carry it back.
4. The harvest goes into the workstation's storage. Press **E** on the workstation to open that storage and take it out.

If the storage is full, the farmhand waits beside it holding the harvest until there is room. If the player harvests the target first, or it leaves the plot, the farmhand gives up and goes back.

Farmhands harvest animal products (wool) in animal pens and ripe crops on field plots.

## Getting one

The **Farmhand Workstation Blueprint** ($250) is sold in the shop. Like the other building blueprints, owning it unlocks the workstation in build mode, with a 2×1 footprint.

Build mode places `BP_FarmhandWorkstation` (`Content/_Main/Blueprints/NPC`) for the `FarmhandWorkstationBlueprint` building.

## Settings

On `BP_FarmhandWorkstation` (`AFarmhandWorkstation`):

| Setting | Default | |
| --- | --- | --- |
| `FarmhandCount` | 1 | Farmhands that work here, spawned in front of the crate at the start of play |
| `AdjacentDistance` | 200 (two tiles) | How far a plot can be from the workstation and still count as next to it |
| `FarmhandClass` | `AFarmhand` | Swap in a Blueprint to restyle farmhands |
| `Storage` | 30 slots | Where the harvest goes |

Removing the workstation removes its farmhands.

On a farmhand (`AFarmhand`): `WalkSpeed` (220), `HarvestReach` (110), `HarvestTime` (1 s), `LookInterval` (1 s), `GiveUpTime` (20 s), `HarvestAnimation`, `IdleAnimation`, `WalkAnimation` and `WalkStrideSpeed` (137 cm/s).

## Pathfinding

Farmhands walk on a navmesh, so they go round barns, workstations and anything else with collision.

- `UFarmNavigationSubsystem` (`Core/FarmNavigationSubsystem.h`) gives every game world a navmesh. At begin play it spawns a navmesh bounds volume over the tile grid, plus 5 m on each side, so `Lvl_Main` doesn't need one. A level that already has a `NavMeshBoundsVolume` keeps its own.
- The navmesh builds at runtime (`RuntimeGeneration=Dynamic` in `Config/DefaultEngine.ini`). It updates as buildings are placed and removed.
- Each farmhand has an `AAIController`. `AFarmhand::WalkTo` asks it to `MoveToLocation`, and only asks again when the target moves more than 50 cm. The path ends a little inside the reach, so the harvest and delivery checks still pass.
- Pen fences are solid, so farmhands go in and out of pens by the gate (see `animals.md`).
- With no navmesh, as in the unit tests' empty worlds or for the first moment before it builds, they walk in a straight line and retry pathing every second.

Press **P** in the editor viewport (or type `show Navigation`) to see the navmesh while playing.

## Look

Farmhands are the **Worker** (hard hat and orange vest) from the same Quaternius pack as the player and the shopkeeper, so they read apart from them. The workstation is built from the Stylized Farm Objects pack (`Crate`, `Fork`, `Shovel`, `Hoe` in `Environment/FarmProps`). Both packs are free (see the README credits).

`UFarmerAnimInstance` (`Character/FarmerAnimInstance.h`), which the player uses too, animates them in C++ with no animation Blueprint:
- It fades between `Anim_Idle` and `Anim_Walk` (0.2 s) when they start and stop.
- It plays the walk at `speed / WalkStrideSpeed`, so their feet keep pace with the ground. `Anim_Walk`'s planted foot moves at 136 cm/s at normal speed, or 125 at the farmhand's 0.92 scale, so a farmhand at 220 walks at about 1.8×.
- It fades the harvest grab in over the walk and back out.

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
- the walk blend and walk rate, and the harvest grab fading in and ending (`Animation`);
- the navmesh bounds covering the grid (`NavigationBounds`);
- in `Lvl_Main` (`InGame`): a navmesh gets built, the farmhand follows a navmesh path to the starter sheep, their walk animation plays, and harvesting plays the harvest effect.
