# Crops

Three crops grow in farmland plots. Hold the seeds and use them (Space or left click) on a field tile to plant, water the crop, and harvest it when ripe.

| Crop | Seeds cost | Sells for | Growth stages (`DT_CropGrowth`) | Shop unlock | In winter, outdoors | Model |
| --- | --- | --- | --- | --- | --- | --- |
| Wheat | $5 | $12 | 3 stages of 1 watered second | From the start | Rests until spring | `SM_Wheat_1`–`4` |
| Carrot | $8 | $20 | 3 stages of 1.5 watered seconds | 10 tiles cleared | Hardy: 30% speed | `SM_Carrot_1`–`4` |
| Potato | $7 | $22 | 3 stages of 2 watered seconds | $80 earned | Hardy: 25% speed | `SM_Beet_1`–`4` (beet stands in for potato) |

A stage only counts down while the crop is watered; each watering lasts `WaterSeconds` (30 s). The slower crops earn a little more per growth time than wheat, so they are worth unlocking, but wheat is the one the mill and the sheep use.

## Adding a crop

1. Add a value to `EPlantType` in `Tilemap/TileGrid.h`. The `DT_CropGrowth` row is found by that value's name.
2. Add the row to `DT_CropGrowth` (stage times, water time, one mesh per stage plus the ripe one).
3. Add the seed (`Seed`) and crop (`Crop`) rows to `DT_Items` and its CSV, with icons in `Art/Icons`, then run the item scripts (see `item-assets.md`).
4. Map them in `ATileGrid::PlantForSeed` (seed item → plant) and `ATileGrid::CropItemFor` (plant → harvested item).
5. Add the crop to `AnimalFarm.Crops.AllCrops`, which plants, grows and harvests every crop with the shipped tables.
