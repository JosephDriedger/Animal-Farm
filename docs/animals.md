# Animals and pens (#14–#17)

## Animal (`AFarmAnimal`, #14)

`Source/AnimalFarm/Public/Animals/FarmAnimal.h`. Each kind of animal gets its own Blueprint. `BP_Sheep` in `Content/_Main/Blueprints/Animals` eats `DA_Wheat` and gives `DA_Wool`, which the loom weaves into cloth. `BP_Cow` eats `DA_Wheat` and gives `DA_Milk`, which the cheese press turns into cheese (see `storage-and-shop.md`). `BP_AnimalPen` in the same folder turns `SheepCrate` into `BP_Sheep` and `CowCrate` into `BP_Cow`. Set these under **Animal**:

| Property | Meaning |
| --- | --- |
| `AcceptedFood` | What it eats. Leave it empty and any crop will do. |
| `ProductItem` | What an adult gives, such as wool. Leave it empty and the animal gives nothing. |
| `GrowthTable` / `GrowthRow` | Where its growth rules come from (see below). `GrowthRow` left empty means the Blueprint's name without `BP_`. |
| `DaysToGrow` / `BabyScale` | Fallbacks used only when the growth table has no row for the animal. |
| `BabyMesh` / `AdultMesh` | Optional skeletal mesh for each stage. If neither is set, the Blueprint's own mesh is used and scaled. |

The cube placeholder body only shows while the animal has no skeletal mesh.

### State

- `GetStage()` returns `Baby` or `Adult`.
- `IsFedToday()` says whether the animal has eaten today.
- `GetDaysFed()` returns how many meals (fed days) it has eaten.
- `GetGrowthProgress()` goes from 0 (newborn) to 1 (adult).
- `GetMealsTowardProduct()` counts an adult's meals towards its next product.
- `HasProductReady()` says whether there is a product to collect.

The animal's need indicator (#52) only tracks food. It shows "hungry" until the animal is fed.

### A day

`AdvanceDay()` ends the current day:

- A fed day is one meal. A hungry day counts for nothing, but takes nothing away either.
- A baby grows a little bigger with each meal, and becomes an adult after `MealsToGrow` meals.
- A fed adult counts a meal towards its product, which is ready after `MealsPerProduct` meals. Until it's collected, meals don't count towards the next one.
- Every animal is then hungry again.

The day/night cycle (#37) calls `AFarmAnimal::AdvanceDayForAll(World)` at midnight. To skip ahead, type `Farm.NextDay` in the console (`~`). Feed troughs can feed animals automatically (see `day-cycle-and-automation.md`).

### Growth table (#36)

`Content/_Main/Data/DT_AnimalGrowth` (row struct `FAnimalGrowthRow`, `Data/AnimalGrowthData.h`) holds one row per kind of animal. Edit it in the editor, or edit `DT_AnimalGrowth.csv` and reimport.

| Column | Meaning | Sheep | Cow |
| --- | --- | --- | --- |
| Row name | The kind: the Blueprint's name without `BP_`. | `Sheep` | `Cow` |
| `MealsToGrow` | Meals a baby eats before it becomes an adult. | 3 | 4 |
| `BabyScale` | A newborn's size next to an adult. | 0.6 | 0.55 |
| `MealsPerProduct` | Meals an adult eats for each product. | 1 | 1 |

A new kind of animal only needs a Blueprint and a row. Saves keep each animal's meals and its count towards the next product.

### Hooks

- `OnFed(Animal, Food)` fires after a successful feed.
- `OnStageChanged(Animal, NewStage)` fires when a baby grows up.
- `SetStage` sets the stage directly, for loading a save.

## Pen (`AAnimalPen`, #15, #17)

The pen is a rectangle, aligned with the grid. Its origin sits on the ground in the middle.

| Property | Meaning |
| --- | --- |
| `HalfSize` | Half the pen's width and depth. In code, set it with `SetHalfSize`. |
| `Capacity` | The most animals the pen holds. |
| `AnimalsByCrate` | Which animal each crate holds, keyed by the crate's item ID (`SheepCrate` → `BP_Sheep`, `CowCrate` → `BP_Cow`). |
| `DefaultAnimalClass` | The animal used for a crate that isn't listed. |
| `FenceMargin` | How far animals stay from the fence. |
| `GateWidth` | Width of the gap the gate leaves (140). |
| `GateYaw` | Which side the gate is on. Set for you when play begins and when the pen is moved. |
| `FenceWallHeight` | Height of the invisible fence walls (120). |

The fence is the wooden panel and post from **Stylized farm objects** (LOLIPOP on Fab, CC-BY: credit required). Each side is filled with whole panels, stretched slightly to fit, with a post at each corner and either side of the gate, at `FenceHeightScale` (0.6, about 85 cm) so the camera sees in. Change `FenceMesh`, `PostMesh` and `FenceHeightScale` on `BP_AnimalPen`.

### Fence and gate

The fence is solid. Invisible box walls (`FenceWalls`) run along it and block pawns only: the player, the animals and the farmhands. The mouse cursor, the camera and interaction see through them, so the player can still feed or place animals over the fence.

One side has a gap in the middle with the gate standing open beside it. The gate faces the middle of the farm's tile grid (`FaceGateTowardFarm`), so a pen at the edge of the farm never opens off it. The pen does this when play begins, and the placement system does it again when a pen is moved.

The walls cut the navmesh. Farmhands still go in and out by the gate: `GetRouteWaypoint` sends them to the spot just outside the gate, then just inside, then on to the animal, and the reverse on the way out. `AnimalFarm.Animals.PenFence` covers the walls, the gate, the routing and the gate turning.

The placement system (#28) should spawn an `AAnimalPen` (or a Blueprint of one) for each animal-pen plot and call `SetHalfSize` with the plot's size.

## Placing animals (#15)

1. Hold an animal crate.
2. Face the pen or stand inside it, then left-click.

A baby animal appears at a random spot inside the pen, and the crate is used up.

If the player is not facing a pen or standing in one, or the pen is full, nothing happens and the crate is kept. Aiming at an animal already in the pen counts as aiming at that pen.

## Feeding (#16)

Hold food the animal eats and left-click it. Each animal eats once a day, and the food is used up. The need indicator updates, and `OnFed` tells the growth system.

Feeding the pen itself feeds the first hungry animal in it that eats that food.

## Collecting

Press E on an adult, or left-click it with an empty hand, to put its product into the inventory.

## Selling and moving a grown animal

Press E on an adult that has nothing to collect. A prompt asks whether to take it. Say yes and the animal leaves its pen and goes into the inventory as its grown item: `Sheep` (Grown Sheep, $100) or `Cow` (Grown Cow, $300) in `DT_Items`.

- Sell it on the shop's Sell tab or leave it in a shipping cart, like any crop or product.
- Or hold it and use it (left-click) on a pen, the same way as a crate. It goes back in as an adult that hasn't eaten today, so it can move to another pen.

Babies can't be taken. An adult with wool or milk waiting gives that first, so the first E collects the product and only the next one asks. With no room in the inventory, the error sound plays and the animal stays.

In code:

| Call | Does |
| --- | --- |
| `AFarmAnimal::GetGrownItem()` | The item the animal becomes. It is `GrownItem` if set, otherwise the catalog's `GrownAnimal` item with the growth row's name. `BP_Sheep` and `BP_Cow` leave `GrownItem` empty and find `Sheep` and `Cow`. |
| `AFarmAnimal::CanBeTaken()` / `TakeInto(Inventory)` | Takes an adult with no product waiting. It removes it from its pen and the world. Nothing changes if the item doesn't fit. |
| `APlayerCharacter::OfferToTakeAnimal(Animal)` | The prompt E shows. With no menus, as in a test world, it takes the animal straight away. |
| `AAnimalPen::AnimalClassForGrownItem(Item)` | Finds which animal Blueprint an item is, by asking each class in `AnimalsByCrate` (and `DefaultAnimalClass`) for its grown item. A new kind of animal needs no extra pen setting. |
| `AAnimalPen::CanTakeGrownAnimal(Item)` / `PlaceGrownAnimal(Item)` | Puts a grown animal item back into the pen as an adult. |

`AnimalFarm.Animals.TakeGrown` covers taking, the product-first rule, putting it back, full pens and bags, and selling.

A new kind of animal only needs a `GrownAnimal` row in `DT_Items` named like its growth row, or `GrownItem` set on its Blueprint.

## Wandering (#17)

Each animal waits a random time from `IdleTime`, then walks at `WalkSpeed` to a random spot in its pen. It gives up on a spot after 8 seconds in case something blocks it.

Every tick it is pulled back inside the fence, so pushing it never moves it out of the pen. Wandering needs no nav mesh or AI controller.
