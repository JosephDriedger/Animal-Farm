# Player: controls, camera, interaction and tools (#9–#13)

## Controls

Built in code by `UFarmInputConfig` (`Source/AnimalFarm/Private/Input/FarmInputConfig.cpp`), not as editor assets. Change a binding there. The `AnimalFarm.Player.InputBindings` test fails if an action loses its keyboard or gamepad key, or if two buttons share a key.

| Action | Keyboard / mouse | Gamepad |
| --- | --- | --- |
| Move | WASD, arrow keys | Left stick |
| Zoom | Ctrl + mouse wheel | Right stick up/down |
| Switch held item | Mouse wheel (down for next, up for previous), 1-8 | Right / left shoulder |
| Interact | E | A / Cross |
| Use held item | Left click, Space | X / Square, Right trigger |
| Put a tile back | Right click | Left trigger |
| Inventory | I, Tab | Y / Triangle |
| Drop held item | G | D-pad down |
| Build mode | B | D-pad up |
| Pause | Esc, P | Start |
| Settings | F10 | |
| Farm journal | J | Milestones and rank |
| Skip the guide | F1 | |

The mouse wheel is mapped twice: to `HotbarScroll` on its own, and to `Zoom` with a chord on `ZoomModifier` (Ctrl). Enhanced Input sees the chord and blocks the plain wheel mapping while Ctrl is held, so Ctrl and the wheel zoom without switching items. The wheel steps once per notch, skipping empty slots like the shoulders do; a touchpad's small scrolls add up to a notch (`APlayerCharacter::ScrollHotbar`, tested by `AnimalFarm.Player.HotbarWheel`). Q and R are free.

The old `IMC_DefaultActions` / `IMC_GroundMovement` assets are still added by the controller, but nothing binds their actions any more, and the code context outranks them. They can be deleted in the editor once nothing else needs them.

## Movement and camera

Movement is relative to the camera: up on the stick walks away from the camera. The character turns to face the way it walks.

The camera looks down at a fixed angle. Tune it on `BP_PlayerCharacter` under **Camera**: `CameraPitch`, `CameraYaw`, `MinZoom`/`MaxZoom`/`DefaultZoom`, `ZoomStep`. To stop the camera showing past the edge of the farm, turn on `bClampCameraToBounds` and set `CameraBounds` to the farm's XY rectangle.

The player can't walk through anything with blocking collision, which already covers uncleared tiles. Plots and buildings (#28, #29) need blocking collision on their meshes for the same to apply.

## Interaction target

Every tick the player picks the nearest thing roughly in front of it, within `InteractReach`, that implements `IInteractable` or `IFarmToolTarget`. A flat marker sits under that target. With no target, the marker sits on the tile in front. The target's meshes also get custom depth turned on, so an outline post-process material will pick them up if the level adds one.

- **E** calls `IInteractable::Interact` on the target (shop stall, storage, pickups). On something that only takes tools, E harvests empty-handed. On a grown animal with nothing to collect, it asks whether to take the animal (see [animals.md](animals.md)).
- **Left click** uses the held item.

## Tools

The held item decides the action (`FarmTools::ActionForItem`):

| Held | Action | Uses up one? |
| --- | --- | --- |
| Nothing | Harvest | |
| Hoe | Clear | |
| Watering can | Water | |
| Seeds | Plant | Yes |
| Animal crate | PlaceAnimal | Yes |
| Grown animal (Grown Sheep) | PlaceAnimal: back into a pen as an adult | Yes |
| Crop | Feed | Yes |

The player calls `ApplyFarmTool(Action, Player, Item)` on the target. Implement `IFarmToolTarget` (C++ or Blueprint) on crops, plots, animals and pens, and return `true` only when the action happened. The player handles the item and the sound. Clearing land needs no target: with the hoe, the player removes the top tile one cell in front. An animal crate needs no target either: it goes into the pen the player is facing or standing in (see [animals.md](animals.md)).

If no tool target takes the action, `OnHeldItemUseRequested` is broadcast as before, so Blueprints built against that still work.
