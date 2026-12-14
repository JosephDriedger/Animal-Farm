# Farm buildings, roads and decorations

Buildings stand on the farm as finished models (all but the greenhouse, which is built in code), and the player can lay roads and put down decorations in build mode.

![A farmyard: barn, mill, silo, wind pump and warehouse along a cobbled road, with lanterns, a fountain, trees and a well in front](images/farmyard.png)
![Decorations up close: a fountain, lanterns, a tree and a well](images/farmyard-decorations.png)

## Building models

| Building | Model | Footprint |
| --- | --- | --- |
| Barn | Red barn with doors and windows | 4 × 3 |
| Warehouse | Big barn | 5 × 4 |
| Mill | Stone windmill. Its blades turn while it has wheat to grind. | 2 × 2 |
| Shipping cart | Wooden cart | 2 × 1 |
| Greenhouse | Glass house, built in code ([seasons-and-weather.md](seasons-and-weather.md#greenhouse)) | 4 × 3 |
| Cheese press | A rack of barrels | 1 × 1 |
| Loom | A long table with coils of yarn on it | 2 × 1 |
| Feed trough | A row of three wooden crates | 2 × 1 |
| Farmhand workstation | A workbench with drawers, and a bucket at its end | 2 × 1 |
| Sprinkler | A garden impact sprinkler: a wooden stake, a riser pipe and a nozzle arm. Made for this project (`Art/Models/Sprinkler/`), since no free model fit. | 1 × 1 |



![The workshop buildings: the feed trough crates, the cheese press barrels, the loom table with yarn, and the farmhand workbench](images/farmyard-workshops.png)

- A model is scaled evenly to fit its footprint and turned so its front faces the camera. It stands on plain earth, with no foundation pad or edging.
- It blocks the player and farmhands, and the interact check finds it, but the camera sees past it.
- How it works: `AGridPlacement::Models` maps a build option ID to an `FFarmBuildingModel`, which lists one or more meshes that share the same space (a barn and its doors, a windmill and its blades). Loose props get an offset each in `Offsets`, which puts the loom's yarn on its table and lines up the trough's crates. When `SpawnBuilding` spawns a building, `FarmBuildingModels::Dress` adds the model's parts to the actor and hides its placeholder props. `AMill::UseBlades` moves the windmill's blades onto the mill's turning hub. The plot is flagged `bNoFoundation`, so `ATileGrid` draws plain earth under it with no edging.

## Roads

| Road | Cost | Texture |
| --- | --- | --- |
| Cobblestone Road | 1 stone a tile | Poly Haven `cobblestone_floor_04` |
| Gravel Path | ½ stone a tile, rounded up | Poly Haven `gravel_floor` |

- Roads are dragged out like plots: any size from 1 × 1 to 12 × 12. They start at 1 × 3.
- They're walked over, so they block nothing and leave the navmesh alone. Nothing else can be built on them.
- They move and come up like any plot. Removing one refunds its stone.
- How it works: `AFarmRoad` lays one paving tile per cell (an instanced plane with `M_RoadCobblestone` or `M_RoadGravel`) just above the ground.

## Decorations

Decorations are always in the build menu, under **Roads & Decorations**. No blueprint is needed. They're paid for in wood and stone and do nothing but look nice.

| Decoration | Footprint | Cost | Model |
| --- | --- | --- | --- |
| Lantern | 1 × 1 | 2 wood, 1 stone | Kenney `lantern` |
| Bench | 1 × 1 | 4 wood | Kenney `stall-bench` |
| Hedge | 1 × 1 | 3 wood | Kenney `hedge-large` |
| Tree | 1 × 1 | 5 wood | Kenney `tree-high-round` |
| Boulder | 1 × 1 | 6 stone | Kenney `rock-large` |
| Well | 1 × 1 | 4 wood, 10 stone | Quaternius `Well` |
| Fountain | 2 × 2 | 20 stone | Kenney `fountain-round`, `fountain-center` |
| Chicken Coop | 2 × 2 | 15 wood | Quaternius `ChickenCoop` |
| Water Tower | 2 × 2 | 20 wood, 5 stone | Quaternius `WaterTower` |
| Silo | 2 × 2 | 10 wood, 20 stone | Quaternius `Silo` |
| Wind Pump | 2 × 2 | 25 wood | Quaternius `TowerWindmill` |
| Shed | 3 × 3 | 30 wood, 5 stone | Quaternius `SmallBarn` |

- They move, and come down for a full refund, like buildings.
- How it works: each is an `AFarmDecoration` (an empty actor) dressed in its model by placement. The list is `UBuildModeComponent::DecorOptions`, and prices are rows in `DT_BuildCosts`. To add one, add a row to `GridPlacement::ModelSpecs`, a `Decor(...)` line in the build mode constructor, and a cost row.

## Assets

- `Content/_Main/Environment/Buildings/Farm/`: Quaternius LowPoly Farm Buildings (CC0).
- `Content/_Main/Environment/Decor/`: Kenney Fantasy Town Kit (CC0). Its props share one palette texture, `colormap`, through `M_KenneyColormap`. The texture has no mipmaps, so colours don't blur to grey from the camera's height.
- `Content/_Main/Environment/Roads/`: Poly Haven textures (CC0), 2K.
- `Content/_Main/Environment/Buildings/Workshop/`: Quaternius Fantasy Props MegaKit (CC0, free Standard version). Its props share trim textures through `M_QuaterniusTrim`.
- Raw files and licences are in `Art/ThirdParty/`. See [asset-licenses.md](asset-licenses.md).

## Testing

- `AnimalFarm.FarmBuildings.Models`: a barn in its model, fitted to its footprint, with the right collision; the mill's blades on the hub.
- `AnimalFarm.FarmBuildings.Workshops`: the cheese press, sprinkler, loom, feed trough and workstation each wear their model, fit their footprint and stand on the ground; the yarn sits on the loom's table and the trough's crates stand in a row.
- `AnimalFarm.FarmBuildings.Roads`: costs, paving, collision, moving and removing.
- `AnimalFarm.FarmBuildings.Decorations`: every decoration is offered, priced and placeable; a fountain is placed, moved and removed.
- Screenshots: `Farm.Showcase Farmyard quit` takes the three above.
