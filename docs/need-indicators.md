# Need indicators (#52)

Add a `UNeedIndicatorComponent` to each crop and animal actor. It shows a small badge about 120 units above the actor, drawn in screen space so it is always readable:

| State | Badge |
| --- | --- |
| Needs water | Blue "Needs water" |
| Needs food | Orange "Needs food" |
| Both | Blue "Needs water + food" |
| Cared for | Green "Cared for" (or hidden, with `bHideWhenCaredFor`) |

Configure it per actor:
- **Crops:** `bTracksWater = true`, `bTracksFood = false` (the defaults).
- **Animals:** `bTracksWater = false`, `bTracksFood = true`.

Needs that aren't tracked are ignored and never shown. A new crop or animal starts out needing care.

## Hook-up for growth and animal code (#14, #35)

Call these from the owner whenever its state changes, for example after the watering-can or feed action, or at the start of a new day:

- `SetNeedsWater(bool)` / `SetNeedsFood(bool)` / `SetNeeds(bWater, bFood)`
- `NeedsWater()`, `NeedsFood()` and `IsCaredFor()` read the current state.
- `OnNeedsChanged(bNeedsWater, bNeedsFood)` fires after each change.

The indicator only displays state. The growth system still decides whether growth advances. Move the badge by changing the component's relative location in the actor Blueprint.
