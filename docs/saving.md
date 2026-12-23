# Saving

The pause menu saves to one of three slots (`UFarmSaveGame`, `Core/FarmSaveGame.h`), and the main menu loads them.

A slot holds:
- money, progression (tiles cleared, money earned), the inventory and the selected hotbar slot;
- where the player stood;
- the tile grid: every tile, plot and crop, with its growth and the water left;
- every building placed in build mode (pens, barns, farmhand workstations) and what its storage holds;
- every animal: its kind, where it stood, its stage, days fed, whether it was fed today, whether its product is ready, its meals towards the next product, and its pen.

## Loading

1. The tile grid is cleared and reloaded, plots included.
2. `AGridPlacement::RemoveAllBuildings` takes down the placed buildings. `RestoreBuilding` puts each saved one back on its plot and refills its storage. A workstation spawns its farmhands as usual.
3. Every animal in the world goes, the level's starter sheep included, because the save lists them all. Each saved animal is spawned where it stood, `AFarmAnimal::RestoreState` puts its growth and feeding back, and it rejoins the pen at its saved pen centre.

Loading twice gives the same farm, with nothing doubled.

## Older slots

The format is versioned (`FormatVersion`, now 10: version 4 adds the day and the time of day, see `day-cycle-and-automation.md`; version 5 adds each adult animal's meals towards its next product, which older slots load as 0; version 6 adds the order board, see `orders.md`, and older slots get fresh orders for their day; version 7 adds milestones, see `milestones.md`, and older slots quietly reach whatever they already meet; version 8 records which slot each stack was in, see `inventory.md`, and older slots fill the inventory from the first slot as before; version 9 adds the day's weather, see `seasons-and-weather.md`, and older slots roll it again; version 10 adds the first-day prompts' step, see `first-day-guide.md`, and older slots that are underway have none). To add a version, raise `CurrentFormat` and leave `FormatVersion`'s default at 9: Unreal leaves values that equal their default out of a save, so older slots hold no version and read whatever the default is. A slot from before buildings and animals were saved has `bHasFarmActors` unset, so loading it leaves the level's pens and animals as they are, as before. Slots from before the tile grid was saved likewise leave the grid alone.

## Tests

`AnimalFarm.Save.BuildingsAndAnimals` plays `Lvl_Main`, places a barn with wool in it, sets the two starter sheep to different stages, saves through bytes as a slot on disk would, changes the farm, loads, and checks everything came back once. `AnimalFarm.Menus.SaveSlots` covers the slots themselves.
