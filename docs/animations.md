# Animations (#21, #22)

All action animations, the player and shopkeeper (the Fab Animated Farmer), the sheep and the pen fences come from free packs: CC0 from Quaternius, plus two Fab listings (see `docs/asset-licenses.md`, added by #81). Nothing here was hand-keyed.

## Player (#21)

The player is the cubic low-poly **Animated Farmer** from Fab (the same model as the shopkeeper), with his hat on the `unrealhat_m` bone. `BP_PlayerCharacter` uses `SKM_Farmer_male` with the animation Blueprint `ABP_Farmer`, in `Content/_Main/Character/Farmer`.

- **Idle and walk:** `ABP_Farmer` is the tutorial's `ABP_Bot` retargeted onto the Farmer's skeleton (`RTG_Bot_To_Farmer`). It runs the same locomotion state machine, with the `BS_GroundLocomotion` blend space and clips in `Farmer/Animations/Locomotion`.
- **Actions:** a `DefaultSlot` node sits between the state machine and the output pose. After a tool action succeeds, `APlayerCharacter::PlayActionAnimation` plays that action's clip on the slot. Nothing plays when an action fails.

| Action | Clip (in `Farmer/Animations`) | From |
| --- | --- | --- |
| Clear (hoe) | `anim_Farmer_work_Hoe` | The Farmer pack |
| Water | `anim_Farmer_Farm_Watering` | Universal Animation Library 2, retargeted (`RTG_UAL2_To_Farmer`) |
| Plant | `anim_Farmer_Farm_PlantSeed` | Universal Animation Library 2, retargeted |
| Harvest, Place animal | `anim_Farmer_grab_low` | The Farmer pack |
| Feed, and pressing E on storage, the shop, the shopkeeper or a pickup | `anim_Farmer_grab_medium` | The Farmer pack |

Change these on `BP_PlayerCharacter` under **Animation**:
- `ActionAnimations` and `InteractAnimation` pick the clips.
- `ActionAnimationRate` (1.6 by default) speeds them up, because some clips are slow for gameplay (watering is almost 4 s).
- `bHoldStillDuringAction` stops movement input while an action plays, so the feet don't slide under a full-body clip.

The Farmer pack also has rake and shovel clips (`anim_Farmer_work_Rake`, `anim_Farmer_work_Shovel`) ready for future tools.

### Retargeting

The Farmer uses Unreal's standard mannequin bone names, so most library clips retarget onto him directly.

| Asset | Path |
| --- | --- |
| Universal Animation Library 2 source file | `Art/ThirdParty/Quaternius/UniversalAnimationLibrary2/UAL2_Standard.glb` |
| Imported library (only the clips in use are kept) | `/Game/_Main/Character/UAL2` |
| IK rigs `IK_UAL2`, `IK_Bot`, `IK_Farmer` | `/Game/_Main/Character/Retarget` |
| Retargeters `RTG_UAL2_To_Farmer`, `RTG_Bot_To_Farmer` (and `RTG_UAL2_To_Bot` from the X Bot days) | `/Game/_Main/Character/Retarget` |

Each retargeter's **Root Motion** op is turned off. With it on, a skeleton with no root bone above the hips (the bot's) gets its hips pinned to the floor.

To add another clip:
1. Reimport it from the `.glb`.
2. Open `RTG_UAL2_To_Farmer` and use **Export Selected Animations** into `Farmer/Animations`.

The X Bot clips in `Hero/Animations/Farm` and `ABP_Bot` are no longer used by the game. They are kept for reference and can be deleted.

## Animals (#22)

`BP_Sheep` uses Quaternius' low-poly sheep (`/Game/_Main/Character/Animals/Sheep`, scaled to 0.15). `AFarmAnimal` plays:
- `IdleAnimation` (`SheepArmature_Idle`) while standing,
- `MoveAnimation` (`SheepArmature_Jump`, a small hop) while walking.

Babies use the same model at `BabyScale`.

An animal with no mesh, or a mesh with no clips, still gets `UProceduralMotionComponent` on its visible body: a breathing bob when idle, and a hop and waddle while walking.

## Farmhands

Farmhands use the same Farmer mesh but not `ABP_Farmer`: `UFarmhandAnimInstance` blends the pack's idle and walk in C++ and plays the walk at their real speed, so their feet don't slide. See `farmhands.md`.

## Shopkeeper (#22)

The shopkeeper is the cubic low-poly **Animated Farmer** from Fab (Ursa.Animation, free, Fab Standard License), in `/Game/_Main/Character/Farmer`:
- `SKM_Farmer_male` with `SM_Hat` on the `unrealhat_m` bone (turned -90 pitch, because that bone points up along X).
- It loops `anim_Farmer_idle_basic_01` behind the counter.
- It plays `anim_Farmer_waving_R_hand` once when the player talks to them, then goes back to the idle.

Both clips are set on `BP_Shopkeeper` under **Shopkeeper → Animation**. Setting the mesh hides the cylinder-and-sphere placeholder.

The pack has 32 clips. Only these were imported: idle (2), wave, hoe, rake, shovel, grab (low, medium), walk and run. The rest are in the Fab download if needed. The Farmer uses Unreal's standard mannequin bone names, so clips from other mannequin-based packs play on it directly.
