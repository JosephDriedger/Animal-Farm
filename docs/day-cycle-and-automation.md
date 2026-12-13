# Day/night cycle, automation and autosave

Covers the day/night cycle (#37), sprinklers and feed troughs (#33) and the end-of-day autosave (#41).

## Day/night cycle

`UFarmDayCycleSubsystem` (`Source/AnimalFarm/Public/Environment/`) is a world subsystem in game and PIE worlds. It keeps the day number and the time of day and needs nothing placed in the level.

- A new game starts on day 1 at 7 AM. The sun rises at 6 AM, is highest at noon and sets at 6 PM.
- A whole day takes `Farm.DayLength` real seconds (console variable, default 720: twelve minutes).
- The clock only runs while the game does. The menus pause it along with everything else.
- At midnight a new day starts. First the day's weather is rolled (see `seasons-and-weather.md`). Then every animal moves on a day (`AFarmAnimal::AdvanceDayForAll`). Then `OnNewDay` fires. Then the farm autosaves.
- Lighting: it finds the level's sun (the directional light used as the atmosphere sun light, or else the first directional light) and its sky light. It makes the sun movable and turns it across the sky. It dims the sun to nothing at night and the sky light to 30%, so the farm stays playable in the dark. A level with no lights just keeps the clock.
- The HUD shows the day, the clock, and the season and weather in the top-left. A banner announces each new day, with the season or weather and the slot it autosaved to.

Console commands:

| Command | What it does |
| --- | --- |
| `Farm.NextDay` | Skips to 7 AM the next day, starting it the same way midnight does. |
| `Farm.SetTime <hour>` | Sets the time of day (0-24) without starting a new day. |
| `Farm.DayLength <seconds>` | Real seconds per day. |
| `Farm.Autosave 0/1` | Turns the end-of-day autosave off or on. |

Crop growth still runs on real seconds of water (see `farmhands.md` and the crop growth table). The day only drives the animals, the autosave and the lighting.

## Sprinklers and feed troughs

Both are bought as blueprints in the shop and placed in build mode, like the barn.

- **Sprinkler** (`AFarmSprinkler`, 1×1): every 2 seconds it waters any planted crop within 2 tiles (a 5×5 square) whose water is about to run out. This is the same top-up the watering can gives, so crops in range never stop growing. Ripe crops take no water.
- **Feed trough** (`AFeedTrough`, 2×1): press E to open it and fill it with food. Every 2 seconds it feeds each hungry animal in any pen within 150 units (a tile and a half) of it, using one item that animal eats. Each animal is fed once a day, as with feeding by hand. Its contents are saved with the building.

The models come from the Stylized Farm Objects pack: a fence post with a watering can for the sprinkler, and a stretched crate for the trough. Replace them with proper models when the art arrives.

## Autosave

At the start of each day the farm saves itself (`UFarmMenuSubsystem::Autosave`):

- A farm that was saved to or loaded from a slot autosaves into that slot.
- A new farm that has never been saved takes the first empty slot, which then becomes its slot. It never writes over a slot holding another farm. When every slot is full it skips the autosave.
- Deleting the farm's own slot frees it, so the next autosave finds an empty slot again.

Saves now record the day and the time of day (`FormatVersion` 4). Older slots load with the clock left where it is.
