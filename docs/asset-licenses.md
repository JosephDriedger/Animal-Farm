# Asset sources and licenses (#7)

Every asset that ships with Animal Farm, where it came from, and whether its license lets us use it. Add a row whenever you import something from outside the project, **before** you commit it.

Last checked: 2026-12-13, against everything tracked under `Content/` and `Art/`, plus every engine and plugin asset those reference (found with the asset registry).

## Summary

- **Free CC0 packs from Quaternius** (sheep and cow, farming animations) are listed below. The sheep arrived with #86.
- **One free Fab listing**, Stylized farm objects (CC-BY, credited in the README), makes up the pen fences and farm props (#86).
- **The people are CC0 characters from Quaternius** (Ultimate Modular Men). They replaced Fab's Animated Farmer on 2026-12-23: the Fab Standard License doesn't allow sharing the source files, and this repo is public.
- **Free CC0 textures and models from Poly Haven** make up the ground and the wild plants (see [landscape.md](landscape.md)).
- **Free CC0 building and decoration models** come from Quaternius (LowPoly Farm Buildings, Fantasy Props MegaKit) and Kenney (Fantasy Town Kit), and the road textures from Poly Haven (see [farm-buildings.md](farm-buildings.md)).
- **Free CC0 sounds** come from Kenney (Interface Sounds, RPG Audio) and from rubberduck, isaiah658 and Luke.RUSTLTD on OpenGameArt (see [audio.md](audio.md)). They were added on 2026-12-20.
- All other content is ours, Epic engine content, or Mixamo. All of it passes.
- The leftover Lecture8552 demo assets (see [Removed](#removed)) had no recorded source and nothing used them, so they were deleted instead of checked.

## Rules we check against

| Source | License | What it allows | What to watch |
| --- | --- | --- | --- |
| [FAB](https://www.fab.com/eula) (Standard License) | FAB Standard License | Use in any Unreal Engine project, including commercial | Don't redistribute the source files on their own: keep the repo private, and don't put pack files in a public download. Read each listing in case it uses a different license (some are CC-BY and need credit). |
| Unreal Engine content (`/Engine`, engine plugins) | [Unreal Engine EULA](https://www.unrealengine.com/eula) | Use in products made with Unreal Engine | Same as FAB: don't ship it outside an Unreal build. |
| [Mixamo](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html) | Adobe General Terms (Mixamo FAQ) | Royalty-free use of characters and animations in games, personal and commercial | Don't redistribute the raw characters or animations on their own. |
| [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) (e.g. Quaternius, Kenney) | Public domain dedication | Anything, including redistribution. No credit needed | Keep the pack's `License.txt` next to the raw files in `Art/ThirdParty/`. Credit is welcome but optional. |
| [SIL Open Font License 1.1](https://openfontlicense.org) (e.g. Google Fonts) | OFL 1.1 | Use, embed and ship fonts in a game, including commercial | Keep `OFL.txt` next to the font files. A font with a Reserved Font Name must be renamed if modified. Don't sell the font on its own. |
| Made by the team | Project license ([LICENSE](../LICENSE)) | Anything | Keep the source file (SVG, PNG, CSV) in the repo. |

## Assets

| Asset(s) | Path | Source | License | Status |
| --- | --- | --- | --- | --- |
| Item icons (28): Barn/Warehouse/ShippingCart/Mill/CheesePress/Loom/FeedTrough/Sprinkler/FarmhandWorkstation blueprints, Hoe, Sheep, SheepCrate, Cow, CowCrate, Milk, Stone, WateringCan, Wheat, WheatSeed, Carrot, CarrotSeed, Potato, PotatoSeed, Flour, Wood, Wool, Cheese, Cloth | `Content/_Main/UI/Icons/T_Icon_*`, sources in `Art/Icons/*.svg`, `*.png` | Drawn for this project (JosephDriedger) | Ours | Pass |
| Hero meshes `SK_XBot`, `SK_YBot`, skeleton `SKL_Bot`, physics `PHYS_Bot`, materials `MI_Alpha_*`, `MI_Beta_*` | `Content/_Main/Character/Hero/` | Mixamo X Bot and Y Bot, brought in with the lecture tutorial | Mixamo | Pass |
| Hero animations `Anim_Idle`, `Anim_Walking`, `Anim_WalkBack`, `Anim_StrafeLeft`, `Anim_StrafeRight`, `Anim_Floating`, blend space `BS_GroundLocomotion`, `ABP_Bot` | `Content/_Main/Character/Hero/Animations/` | Mixamo animations, assembled in the lecture tutorial | Mixamo | Pass. `Anim_Floating` is from the removed flying mechanic and can go when #21 adds the farm animations. |
| Item data `DT_Items`, `DA_*` item assets | `Content/_Main/Data/` | Made for this project | Ours | Pass |
| Blueprints `BP_PlayerCharacter`, `BP_AnimalFarmGameMode`, `BP_AnimalFarmPlayerController`, `BP_TileGrid`, `WBP_MainHUD` | `Content/_Main/` | Made for this project | Ours | Pass |
| Input actions and mapping contexts | `Content/_Main/Input/` | Made for this project | Ours | Pass |
| Level `Lvl_Main` | `Content/Lvl_Main.umap` | Made for this project | Ours | Pass |
| Basic shapes (`Cube`, `Sphere`, `BasicShapeMaterial`), `WorldGridMaterial`, `DefaultTexture`, `BasicTemplateMaterial`, `m_SimpleVolumetricCloud_Inst`, `TutorialAnimationBlueprint` | `/Engine/...` | Unreal Engine 5.8 | UE EULA | Pass |
| Niagara template systems `DirectionalBurst`, `RadialBurst` (used by the farm effects, see `effects.md`) | `/Niagara/DefaultAssets/Templates/Systems/` | Unreal Engine 5.8 Niagara plugin | UE EULA | Pass |
| ACL compression settings, `FBXLegacyPhongSurfaceMaterial` | `/ACLPlugin`, `/InterchangeAssets` (engine plugins) | Unreal Engine 5.8 | UE EULA | Pass |
| Sheep model `Sheep` with its skeleton, materials and clips `SheepArmature_Idle`, `SheepArmature_Jump` (#86) | `Content/_Main/Character/Animals/Sheep/`, raw file `Art/ThirdParty/Quaternius/FarmAnimals/Sheep.fbx` | [Farm Animals pack by Quaternius](https://opengameart.org/content/lowpoly-animated-farm-animal-pack) | CC0 1.0 (`License.txt` kept) | Pass |
| Cow model `Cow` with its skeleton, materials and clips `CowArmature_Idle`, `CowArmature_Walk` | `Content/_Main/Character/Animals/Cow/`, raw file `Art/ThirdParty/Quaternius/FarmAnimals/Cow.fbx` | [Farm Animals pack by Quaternius](https://opengameart.org/content/lowpoly-animated-farm-animal-pack) (the same pack as the sheep) | CC0 1.0 (`License.txt` kept) | Pass |
| Farming and NPC clips (chop, watering, plant, harvest, chest open, folded-arms idle, nod), the library mesh and skeleton, IK rigs and retargeter (#86) | `Content/_Main/Character/UAL2/`, `Content/_Main/Character/Hero/Animations/Farm/`, `Content/_Main/Character/Retarget/`, raw file `Art/ThirdParty/Quaternius/UniversalAnimationLibrary2/UAL2_Standard.glb` | [Universal Animation Library 2 (Standard) by Quaternius](https://quaternius.itch.io/universal-animation-library-2) | CC0 1.0 (`License.txt` kept) | Pass |
| People: `SK_Farmer` (player and shopkeeper), `SK_Worker` (farmhands), their shared skeleton, materials and 10 clips | `Content/_Main/Character/ModularMen/`, raw files `Art/ThirdParty/Quaternius/UltimateModularMen/` | [Ultimate Modular Men Pack by Quaternius](https://quaternius.com/packs/ultimatemodularcharacters.html), downloaded from Poly Pizza ([Farmer](https://poly.pizza/m/7pn3R6hPvE), [Worker](https://poly.pizza/m/Yg2bQZO6Hj)). Three of the clips come from Universal Animation Library 2 (above), and the hoeing clip was made for this project. | CC0 1.0 (`License.txt` written from the listings) | Pass |
| Pen fences, workstation, shop stall, warehouse, shipping cart and mill props: `Fence_spaces`, `Fence_post`, `Crate`, `Crate_side_long`, `Fence_plank_long` (used), plus the pack's other fences, crate, tools, stones and grass, `Farm_objects_material` and textures (#86) | `Content/_Main/Environment/FarmProps/`, raw files `Art/ThirdParty/Fab/StylizedFarmObjects/` | [Stylized farm objects (mobile game-ready) by LOLIPOP](https://www.fab.com/listings/7a3d87bd-bf95-4ebe-b48b-ce156993fa01) (free) | CC-BY 4.0 | Pass. Credited in the README. |
| Crops: `SM_Wheat_1`-`4`, `SM_Carrot_1`-`4`, `SM_Beet_1`-`4` (growth stages; beet stands in for potatoes) and `SM_Wheat_Crop`, `SM_Carrot_Crop`, `SM_Beet_Crop` (produce on the shop stall), with their materials | `Content/_Main/Environment/Crops/`, raw files `Art/ThirdParty/Quaternius/NatureCrops/` | [LowPoly Crops Pack by Quaternius](https://opengameart.org/content/lowpoly-crops-pack) | CC0 1.0 (`License.txt` written from the listing; credited in the README) | Pass |
| UI kit: `T_UI_panel_brown`, `T_UI_panel_brown_dark`, `T_UI_button_brown`, `T_UI_banner_classic_curtain`, `T_UI_round_brown`, `T_UI_scrollbar_brown`, `T_UI_progress_green` (#89) | `Content/_Main/UI/Kit/`, raw files `Art/ThirdParty/Kenney/UIPackAdventure/` | [UI Pack - Adventure by Kenney](https://kenney.nl/assets/ui-pack-adventure) | CC0 1.0 (`License.txt` kept) | Pass |
| Ground textures `T_LeafyGrass`, `T_SparseGrass`, `T_FarmSoil`, `T_StonyDirtPath`, `T_GravelFloor` (each `_D`, `_N`, `_ARM`) | `Content/_Main/Environment/Terrain/Textures/`, licence note `Art/ThirdParty/PolyHaven/License.txt` | [Poly Haven](https://polyhaven.com/textures) | CC0 1.0 (`License.txt` written from polyhaven.com/license; raw downloads not kept) | Pass |
| Wild plants and rocks: grass_medium_02, nettle_plant, dandelion_01, fern_02, shrub_02, shrub_04, stone_01, rock_moss_set_01, rock_moss_set_02, boulder_01, tree_stump_01, dead_tree_trunk, island_tree_02, tree_small_02, with their textures and materials | `Content/_Main/Environment/Nature/`, licence note `Art/ThirdParty/PolyHaven/License.txt` | [Poly Haven](https://polyhaven.com/models) | CC0 1.0 (`License.txt` written from polyhaven.com/license; raw downloads not kept) | Pass |
| Font faces `Fredoka_Regular`, `Fredoka_SemiBold` (#89) | `Content/_Main/UI/Fonts/`, raw files `Art/ThirdParty/Fonts/Fredoka/` | [Fredoka on Google Fonts](https://github.com/google/fonts/tree/main/ofl/fredoka), fixed weights made from the variable font | SIL OFL 1.1 (`OFL.txt` kept; credited in the README) | Pass |
| Farm buildings: `Barn`, `BigBarn`, `Windmill`, `Silo`, `Well`, `WaterTower`, `ChickenCoop`, `Small_Barn`, `TowerWindmill` with their doors, windows, blades and colour materials | `Content/_Main/Environment/Buildings/Farm/`, raw files `Art/ThirdParty/Quaternius/FarmBuildings/` | [LowPoly Farm Buildings by Quaternius](https://quaternius.itch.io/lowpoly-farm-buildings) | CC0 1.0 (`License.txt` written from the pack's pages; the download has none) | Pass |
| Decoration props: `cart` (with its wheels), `lantern`, `fountain-round`, `fountain-center`, `fountain-water`, `stall-bench`, `hedge-large`, `rock-large`, `tree-high-round`, palette texture `colormap` | `Content/_Main/Environment/Decor/`, raw files `Art/ThirdParty/Kenney/FantasyTownKit/` | [Fantasy Town Kit by Kenney](https://kenney.nl/assets/fantasy-town-kit) | CC0 1.0 (`License.txt` kept) | Pass |
| Road textures `cobblestone_floor_04`, `gravel_floor` (each `_diff`, `_nor_dx`, `_arm`, 2K) | `Content/_Main/Environment/Roads/`, licence note `Art/ThirdParty/PolyHaven/License.txt` | [Poly Haven](https://polyhaven.com/textures) | CC0 1.0 (raw downloads not kept) | Pass |
| Materials `M_RoadCobblestone`, `M_RoadGravel`, `M_KenneyColormap`, `M_FountainWater` | `Content/_Main/Environment/Roads/`, `Content/_Main/Environment/Decor/` | Made for this project | Ours | Pass |
| Workshop props: `Barrel_Holder`, `Table_Large`, `Rope_1`, `Rope_2`, `FarmCrate_Empty`, `Workbench`, `Workbench_Drawers`, `Bucket_Wooden_1`, trim textures `T_Trim_Furniture_*`, `T_Trim_Metal_*`, material instances `MI_Trim_Furniture`, `MI_Trim_Metal` | `Content/_Main/Environment/Buildings/Workshop/`, raw files `Art/ThirdParty/Quaternius/FantasyPropsMegaKit/` | [Fantasy Props MegaKit by Quaternius](https://quaternius.itch.io/fantasy-props-megakit) (free Standard version) | CC0 1.0 (`License.txt` kept) | Pass |
| Material `M_QuaterniusTrim` | `Content/_Main/Environment/Buildings/Workshop/` | Made for this project | Ours | Pass |
| Sprinkler model `Sprinkler` | `Content/_Main/Environment/Buildings/Workshop/`, source `Art/Models/Sprinkler/` | Made for this project | Ours | Pass |
| Sounds `S_UIClick`, `S_UIOpen`, `S_UIClose`, `S_UIError`, `S_PromptComplete`, `S_Harvest`, `S_PickUp` | `Content/_Main/Audio/`, raw files `Art/ThirdParty/Kenney/InterfaceSounds/` | [Interface Sounds by Kenney](https://kenney.nl/assets/interface-sounds), downloaded from [Kenney's OpenGameArt upload](https://opengameart.org/content/interface-sounds) | CC0 1.0 (`License.txt` kept) | Pass |
| Sounds `S_ClearTile`, `S_Plant`, `S_Drop`, `S_Sell` | `Content/_Main/Audio/`, raw files `Art/ThirdParty/Kenney/RPGAudio/` | [RPG Audio by Kenney](https://kenney.nl/assets/rpg-audio), downloaded from [Kenney's OpenGameArt upload](https://opengameart.org/content/50-rpg-sound-effects) | CC0 1.0 (`License.txt` kept) | Pass |
| Sounds `S_PlacePlot`, `S_Water` (cut from `sfx100v2_loop_water_01` into `Art/Audio/Water_Pour.wav`) | `Content/_Main/Audio/`, raw files `Art/ThirdParty/Rubberduck/100CC0SFX2/` | [100 CC0 SFX #2 by rubberduck](https://opengameart.org/content/100-cc0-sfx-2) | CC0 1.0 (`License.txt` written from the listing; the download has none) | Pass |
| Sounds `S_Feed`, `S_Buy`, `S_Coin` | `Content/_Main/Audio/`, raw files `Art/ThirdParty/Rubberduck/80CC0RPGSFX/` | [80 CC0 RPG SFX by rubberduck](https://opengameart.org/content/80-cc0-rpg-sfx) | CC0 1.0 (`License.txt` written from the listing; the download has none) | Pass |
| Birdsong in the ambient loop `S_AmbientFarm` | `Content/_Main/Audio/`, raw file `Art/ThirdParty/Isaiah658/AmbientBirdSounds/` | [Ambient Bird Sounds by isaiah658](https://opengameart.org/content/ambient-bird-sounds) | CC0 1.0 (`License.txt` written from the listing). Credit is appreciated, so it is in the README. | Pass |
| Wind in the ambient loop `S_AmbientFarm` | `Content/_Main/Audio/`, raw file `Art/ThirdParty/LukeRUSTLTD/Wind/wind1.wav` | [wind1 by Luke.RUSTLTD](https://opengameart.org/content/wind1) | CC0 1.0 (`License.txt` written from the listing) | Pass |
| Ambient loop `Art/Audio/Ambient_FarmBirdsWind.wav` and watering clip `Art/Audio/Water_Pour.wav` (see [audio.md](audio.md)) | `Art/Audio/` | Mixed and cut for this project from the CC0 clips above | Ours (from CC0 sources) | Pass |

## Removed

These came from the Lecture8552 tutorial. They had no recorded source, nothing in the project referenced them, and their C++ classes had already been deleted (#77), so they were removed rather than checked:

`BP_Cat`, `BP_Crate`, `BP_EnergyPond`, `BP_Safe`, `BP_Shrine`, `BP_ThermalDraft1`, `BP_ThermalDraft2`, `T_Potion_128`, `T_Trophy_128`.

## Adding an asset

1. Check the license on the listing page before downloading.
2. Add a row above: asset, path, source (a link to the listing), license, status.
3. If it needs credit (CC-BY and similar), also credit it in the README.
