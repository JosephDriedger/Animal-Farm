# First-day guided prompts (#57)

There is no separate tutorial level. `UFirstDayGuideComponent` (on `APlayerCharacter` as `GuideComponent`) shows one prompt at a time in a banner at the top of the screen and walks the player through the core loop once:

1. Clear a tile
2. Pick up the materials
3. Place a plot
4. Buy seeds
5. Plant
6. Water
7. Wait for the crops to grow
8. Sell

A prompt advances only when the player does that step. Actions done out of order are ignored, so the banner never skips ahead. Each finished step plays the `PromptComplete` sound (#58). After the last step the banner shows "First Day Complete" for a few seconds and removes itself. **F1** skips the prompts.

## Already reported

| Step | Reported by |
| --- | --- |
| Pick up materials | Collecting a pickup whose item type is `BuildingMaterial` |
| Place a plot | Build mode confirming a plot placement |
| Buy seeds | The shop selling the player a `Seed` item |
| Sell | The shop buying any item from the player |

## Hook-up for tile, crop and growth code

Call this from the action once it succeeds, passing the player pawn:

| Step | Call from |
| --- | --- |
| `ClearTile` | Clearing debris from a tile |
| `Plant` | Planting seeds on a plot |
| `Water` | Watering a crop |
| `WaitForGrowth` | A crop finishing growing (or the first new day) |

C++: `UFirstDayGuideComponent::Report(PlayerPawn, EGuideStep::Water);`
Blueprint: **Report** under *Guide*. It is safe to call on any actor and does nothing once the prompts are done.

## Loaded games

A save keeps the step the prompts were on, and loading it calls `RestoreStep()` to go on from there. Prompts that were finished or skipped stay away. Slots from before the step was saved show the prompts only if the farm is still on day one with nothing cleared or earned.

Set `bShowOnStart = false` on the guide to start a game with no prompts. `Restart()` runs them again from the start.
