# Landscape

The ground and the wild land around the farm use photo-scanned textures and models from [Poly Haven](https://polyhaven.com) (CC0), so the farm sits in something that looks like a real meadow.

![Wild land next to the starting clearing](images/landscape-wild.png)

## Ground

Every tile type has its own ground material. They are all instances of `M_Ground` in `Content/_Main/Environment/Terrain/`:

| Tile | Material | Texture |
| --- | --- | --- |
| Overgrown (wild) | `MI_Ground_Wild` | Leafy grass, tinted green |
| Cleared | `MI_Ground_Cleared` | Stony dirt path |
| Field | `MI_Ground_Field` | Farm soil |
| Pasture | `MI_Ground_Pasture` | Sparse grass |
| Foundation | `MI_Ground_Foundation` | Gravel |

`M_Ground` places its textures by world position, not by tile UVs, so neighbouring tiles of the same type join without a seam. To keep the texture from visibly repeating, it:

- samples each texture twice, at two scales and angles, and blends the two with noise
- darkens and lightens patches with a slower noise (`MacroVariation`)

Each instance can change `TileSize` (metres per repeat, in cm), `Tint`, `MacroVariation`, `NormalStrength` and `RoughnessScale`.

The landscape under the map and the `OuterGround` slab around the grid use `MI_Ground_Wild` too, so the meadow carries on past the grid.

![The starting clearing](images/landscape-farm.png)

## Wild plants

`UTileWildernessComponent` (on `ATileGrid`, as `Wilderness`) grows plants on overgrown tiles:

- Every wild tile gets grass clumps and weeds, plus the odd dandelion, fern, shrub and stone.
- Now and then a tile gets something bigger: a mossy rock, a boulder, a stump, a fallen log or a tree.
- Clearing a tile removes what grew on it. A cleared tile that goes wild again grows the same plants back.
- A plant is placed by where its mesh is, not by its origin (many of the models sit metres away from theirs), and keeps to its own tile, so nothing hangs over cleared or built ground next to it. Trees go by their trunk, so their branches can. A log or rock longer than a tile sits in the middle.
- Each tile's plants come from its cell position and `Seed`, so the land looks the same every time the game loads.

The plants are instanced static meshes with no collision. They don't block the player, animals or building. Small plants stop drawing past about 90 m, so the far wild land costs little to draw.

Each kind of plant is an `FWildPlant` in `Plants`:

| Field | Meaning |
| --- | --- |
| `Mesh` | The mesh to place |
| `PerTile` | How many go on a tile on average. The whole part always grows; the fraction is a chance of one more |
| `Scale` | Random scale range |
| `Sink` | Share of its height pushed into the ground (rocks and logs sit in the soil, not on it) |
| `bCastShadow` | Grass and weeds don't cast shadows; bigger plants do |
| `TrunkRadius` | For trees: how far the trunk and roots reach. 0 = the whole mesh keeps to the tile |
| `CullDistance` | Stop drawing past this distance (0 = always draw) |

## Tree line

`BorderPlants` fill a band `BorderDepth` wide (40 m by default) all around the grid with trees and shrubs. Their `PerTile` counts are per 100 m² instead of per tile. The band hides where the map ends.

![The tree line at the edge of the map](images/landscape-edge.png)

## Turning it on

Plants grow only when the grid's `bGrowWilderness` is on, and only in a game world. The main level's grid has it on. Other grids, such as the ones in tests, have it off so they stay light.

## Materials

The glTF importer gives each model an instance of the engine's `M_GLTF` material. That material can't be used on instanced meshes, and it has no cut-outs for leaves. So:

- Rocks, trunks and branches use `M_NatureOpaque`, a copy of `M_GLTF` that allows instanced and Nanite meshes.
- Grass, weeds, flowers, ferns, shrubs and leaves use `M_Foliage`, a two-sided foliage material that cuts each leaf out with the asset's alpha map.

## Screenshots

`Farm.Showcase Landscape [quit]` saves four views to `Saved/Showcase/`: the clearing, the wild land close up and further out, and the edge of the map.

## Tests

`AnimalFarm.Wilderness.*` checks that:

- plants grow on wild tiles and not on cleared ones
- plants stay on their own tile
- clearing a tile hides its plants and they come back if it goes wild again
- a tile grows the same plants every time
- a reset removes them all
