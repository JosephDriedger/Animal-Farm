# Animations (#21, #22)

## Player (#21)

The player uses the hero's X Bot (`SK_XBot`) with the animation Blueprint `ABP_Bot`, both in `Content/_Main/Character/Hero`.

- **Idle and walk:** `ABP_Bot`'s locomotion state machine (from the lecture tutorial) uses the `BS_GroundLocomotion` blend space and `Anim_Floating`.
- **Actions:** a `DefaultSlot` node sits between the state machine and the output pose. After a tool action succeeds, `APlayerCharacter::PlayActionAnimation` plays that action's animation on the slot, blending in over 0.1 s and out over 0.15 s. Nothing plays when an action fails.

| Action | Animation |
| --- | --- |
| Clear, Water, Plant | `Anim_ToolSwing`: raise the right arm and chop down (0.6 s) |
| Feed, Harvest, Place animal | `Anim_Reach`: lean in and reach forward (0.5 s) |
| Pressing E on storage, the shop, the shopkeeper or a pickup | `Anim_Reach` |

Change these on `BP_PlayerCharacter` under **Animation** (`ActionAnimations`, `InteractAnimation`, `ActionSlot`). Any animation on the bot skeleton (`SKL_Bot`) works.

The two action animations were keyed by hand from the first frame of `Anim_Idle`. They play over the whole body, so the legs hold still for a moment during the action. Replace them with proper animations when they're available, ideally on an upper-body slot so the player can walk while using a tool.

## Animals (#22)

There's no sheep model yet, so animals move their placeholder body with `UProceduralMotionComponent` (`Motion` on `AFarmAnimal`):

- **Idle:** the body slowly rises and falls (`BreathHeight`, `BreathRate`). Each animal starts at a random point, so a pen doesn't breathe in step.
- **Moving:** the body hops in time with the distance walked (`HopHeight`, `HopsPerMetre`) and waddles side to side (`WaddleDegrees`).

It only moves the visible body, never the capsule, so it doesn't affect collision or wandering.

When an animal gets a skeletal mesh (`BabyMesh` or `AdultMesh`):
- If the mesh has an animation Blueprint or an animation asset set, it animates itself and the procedural motion stops.
- If the mesh has no animations of its own, the procedural motion moves the mesh instead.

## Shopkeeper (#22)

Until there's a shopkeeper model, the shopkeeper uses the hero's Y Bot (`SK_YBot`) looping `Anim_Idle`. Setting the mesh hides the cylinder-and-sphere placeholder. Change the mesh and animation on `BP_Shopkeeper`.
