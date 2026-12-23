# Animations (#21, #22)

The people, their animations, the sheep and the cow come from free CC0 packs by Quaternius, and the pen fences from Fab (see `docs/asset-licenses.md`). Only the hoeing clip was made for this project.

## People

Everyone comes from the **Ultimate Modular Men** pack, in `Content/_Main/Character/ModularMen`. They share the skeleton `SKEL_ModularMen`, so every clip plays on all of them.

| Who | Mesh |
| --- | --- |
| The player and the shopkeeper | `SK_Farmer` (the hat is part of the model) |
| Farmhands | `SK_Worker` |

There is no animation Blueprint. `UFarmerAnimInstance` (`Character/FarmerAnimInstance.h`) blends the player's and the farmhands' clips in C++:
- **Moving:** it fades between idle, walk and run by speed (running starts at 300 cm/s), and plays the walk and run at the rate that keeps their feet planted. At play rate 1 the planted foot moves at about 136 cm/s in `Anim_Walk` and 304 cm/s in `Anim_Run`.
- **In the air:** it holds `Anim_Fall`, a mid-stride pose.
- **Actions:** `PlayAction` fades a clip in over the movement, plays it once, and fades it out.

## Player (#21)

After a tool action succeeds, `APlayerCharacter::PlayActionAnimation` plays that action's clip. Nothing plays when an action fails.

| Action | Clip (in `ModularMen/Animations`) | From |
| --- | --- | --- |
| Clear (hoe) | `Anim_Hoe` | Made for this project: two strokes with both hands |
| Water | `Anim_Watering` | Universal Animation Library 2, `Farm_Watering` |
| Plant | `Anim_PlantSeed` | Universal Animation Library 2, `Farm_PlantSeed` |
| Harvest, Place animal | `Anim_Harvest` | Universal Animation Library 2, `Farm_Harvest` |
| Feed, and pressing E on storage, the shop, the shopkeeper or a pickup | `Anim_Interact` | The character pack |

Change these on `BP_PlayerCharacter` under **Animation**:
- `IdleAnimation`, `WalkAnimation`, `RunAnimation` and `FallAnimation` pick the movement clips. The walk and run must start on the same foot.
- `ActionAnimations` and `InteractAnimation` pick the action clips.
- `ActionAnimationRate` (1.6 by default) speeds the actions up, because some clips are slow for gameplay (watering is almost 4 s).
- `bHoldStillDuringAction` stops movement input while an action plays, so the feet don't slide under a full-body clip.

`Farm.Showcase People quit` (see `orders.md`) saves close-ups of the shopkeeper, a farmhand, and the player idle, walking, running, jumping and doing each action to `Saved/Showcase/`.

### Source files

In `Art/ThirdParty/Quaternius/UltimateModularMen`, `Farmer.glb` and `Worker.glb` are the downloads. The game imports `Farmer_Game.glb` (with all the clips) and `Worker_Game.glb` (mesh only, on the Farmer's skeleton). They differ from the downloads in these ways:
- The feet are children of the lower legs. In the download they hang off the root, which Unreal's retargeting doesn't expect.
- Units are metres with no scaled bones, and each character is one mesh.
- Materials are matte, to match the rest of the farm.
- Only the clips the game uses are kept, at 30 fps. The library clips are retargeted onto this skeleton, with the feet held where the original puts them.

To use another clip that already fits `SKEL_ModularMen`, import it onto that skeleton. A clip from Universal Animation Library 2 needs retargeting first, with an IK rig made for `SK_Farmer`.

The game no longer uses `UAL2/` (the imported library) or `Retarget/IK_UAL2` (its IK rig). They are kept as a starting point for retargeting more clips.

## Animals (#22)

`BP_Sheep` uses Quaternius' low-poly sheep (`/Game/_Main/Character/Animals/Sheep`, scaled to 0.15). `AFarmAnimal` plays:
- `IdleAnimation` (`SheepArmature_Idle`) while standing,
- `MoveAnimation` (`SheepArmature_Jump`, a small hop) while walking.

Babies use the same model at `BabyScale`.

An animal with no mesh, or a mesh with no clips, still gets `UProceduralMotionComponent` on its visible body: a breathing bob when idle, and a hop and waddle while walking.

## Farmhands

Farmhands play the shared idle, walk and harvest clips through `UFarmerAnimInstance`, with the walk matched to their speed. See `farmhands.md`.

## Shopkeeper (#22)

The shopkeeper loops `Anim_Idle` behind the counter, and plays `Anim_Wave` once when the player talks to them. Both clips are set on `BP_Shopkeeper` under **Shopkeeper → Animation**. Setting the mesh hides the cylinder-and-sphere placeholder.
