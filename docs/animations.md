# Animations (#21, #22)

All action animations, the sheep, the shopkeeper and the pen fences come from free packs: CC0 from Quaternius, plus two Fab listings (see `docs/asset-licenses.md`, added by #81). Nothing here was hand-keyed.

## Player (#21)

The player uses the hero's X Bot (`SK_XBot`) with the animation Blueprint `ABP_Bot`, both in `Content/_Main/Character/Hero`.

- **Idle and walk:** `ABP_Bot`'s locomotion state machine (from the lecture tutorial) uses the `BS_GroundLocomotion` blend space and `Anim_Floating`.
- **Actions:** a `DefaultSlot` node sits between the state machine and the output pose. After a tool action succeeds, `APlayerCharacter::PlayActionAnimation` plays that action's clip on the slot. Nothing plays when an action fails.

| Action | Clip (in `Hero/Animations/Farm`) |
| --- | --- |
| Clear (hoe) | `Anim_TreeChopping_Loop`: one overhead chop |
| Water | `Anim_Farm_Watering` |
| Plant, Feed, Place animal | `Anim_Farm_PlantSeed`: kneel and put something down |
| Harvest | `Anim_Farm_Harvest` |
| Pressing E on storage, the shop, the shopkeeper or a pickup | `Anim_Chest_Open` |

Change these on `BP_PlayerCharacter` under **Animation**:
- `ActionAnimations` and `InteractAnimation` pick the clips.
- `ActionAnimationRate` (1.6 by default) speeds them up, because the library clips are slow for gameplay (watering is almost 4 s).
- `bHoldStillDuringAction` stops movement input while an action plays, so the feet don't slide under a full-body clip.

### Where the clips come from

The clips are from Quaternius' **Universal Animation Library 2** (free Standard version). They are retargeted from its skeleton onto the bot's:

| Asset | Path |
| --- | --- |
| Source file | `Art/ThirdParty/Quaternius/UniversalAnimationLibrary2/UAL2_Standard.glb` |
| Imported library (only the clips the game uses are kept) | `/Game/_Main/Character/UAL2` |
| IK rigs `IK_UAL2` and `IK_Bot`, retargeter `RTG_UAL2_To_Bot` | `/Game/_Main/Character/Retarget` |

The retargeter's **Root Motion** op is turned off. The bot has no root bone above `Hips`, so with that op on, the hips are pinned to the floor and the pelvis mesh is left on the ground.

To add another clip:
1. Reimport it from the `.glb`.
2. Open `RTG_UAL2_To_Bot` and use **Export Selected Animations** into `Hero/Animations/Farm`.

## Animals (#22)

`BP_Sheep` uses Quaternius' low-poly sheep (`/Game/_Main/Character/Animals/Sheep`, scaled to 0.15). `AFarmAnimal` plays:
- `IdleAnimation` (`SheepArmature_Idle`) while standing,
- `MoveAnimation` (`SheepArmature_Jump`, a small hop) while walking.

Babies use the same model at `BabyScale`.

An animal with no mesh, or a mesh with no clips, still gets `UProceduralMotionComponent` on its visible body: a breathing bob when idle, and a hop and waddle while walking.

## Shopkeeper (#22)

The shopkeeper is the cubic low-poly **Animated Farmer** from Fab (Ursa.Animation, free, Fab Standard License), in `/Game/_Main/Character/Farmer`:
- `SKM_Farmer_male` with `SM_Hat` on the `unrealhat_m` bone (turned -90 pitch, because that bone points up along X).
- It loops `anim_Farmer_idle_basic_01` behind the counter.
- It plays `anim_Farmer_waving_R_hand` once when the player talks to them, then goes back to the idle.

Both clips are set on `BP_Shopkeeper` under **Shopkeeper → Animation**. Setting the mesh hides the cylinder-and-sphere placeholder.

The pack has 32 clips. Only these were imported: idle (2), wave, hoe, rake, shovel, grab (low, medium), walk and run. The rest are in the Fab download if needed. The Farmer uses Unreal's standard mannequin bone names, so clips from other mannequin-based packs play on it directly.
