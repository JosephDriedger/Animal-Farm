# Sound effects and ambient audio (#58)

`UFarmAudioSubsystem` plays every farm sound. Gameplay code asks for a sound by name (`EFarmSound`) and the project settings decide which asset plays, so sounds can be swapped without touching code.

## Assigning sounds

Open **Project Settings > Game > Farm Audio** (saved to `Config/DefaultGame.ini`):

- **Sounds**: one entry per `EFarmSound`. Any sound left unassigned is skipped silently.
- **Ambient Loop**: the farm background loop (birds, wind, animals). Set the asset itself to loop. It starts when a game or PIE world begins play and fades in over **Ambient Fade In Seconds**.

## What is already hooked up

| Sound | Plays when |
| --- | --- |
| `PlacePlot` | Build mode confirms a placement |
| `PickUp` / `Coin` | An item pickup or money pickup is collected |
| `Drop` | The player drops an item |
| `Buy` / `Sell` | A shop transaction succeeds |
| `UIOpen` / `UIClose` | Inventory, storage, shop or build panel opens or closes |
| `UIClick` | A build, shop tab or inventory slot button is pressed |
| `UIError` | A shop trade is refused |
| `PromptComplete` | A first-day prompt is finished (#57) |

## Hook-up for tile, crop and animal code

These actions don't exist in code yet. Call the subsystem from the action once it succeeds:

| Sound | Call from |
| --- | --- |
| `ClearTile` | Clearing debris from a tile |
| `Plant` | Planting seeds on a plot |
| `Water` | Watering a crop |
| `Harvest` | Harvesting a grown crop |
| `Feed` | Feeding an animal |

C++: `UFarmAudioSubsystem::PlayAtLocation(this, EFarmSound::Water, TileLocation);`
Blueprint: **Play At Location** (or **Play** for a non-positioned sound) under *Audio*.

## Volume

Each sound belongs to a channel: `Interface` for UI and prompt sounds, `Effects` for everything else, and `Ambient` for the loop. `Master` scales all of them. `SetChannelVolume(Channel, 0..1)` applies immediately, including to the ambient loop already playing. The settings menu (#55) saves these values.
