# Sound effects and ambient audio (#58)

`UFarmAudioSubsystem` plays every farm sound. Gameplay code asks for a sound by name (`EFarmSound`) and the project settings decide which asset plays, so sounds can be swapped without touching code.

## Assigning sounds

Open **Project Settings > Game > Farm Audio** (saved to `Config/DefaultGame.ini`):

- **Sounds**: one entry per `EFarmSound`. Any sound left unassigned is skipped silently.
- **Ambient Loop**: the farm background loop (birds, wind, animals). Set the asset itself to loop. It starts when a game or PIE world begins play and fades in over **Ambient Fade In Seconds**.

`AnimalFarm.Audio.Assets` fails if any sound has no asset, or if the ambient loop is missing or doesn't loop.

## The sounds

Every sound and the ambient loop has an asset in `Content/_Main/Audio/`. All of them are free CC0 clips (see [asset-licenses.md](asset-licenses.md)).

| Sound | Plays when | Asset | Clip |
| --- | --- | --- | --- |
| `ClearTile` | The hoe clears a tile, or build mode's Remove tool takes something down | `S_ClearTile` | Kenney RPG Audio `chop` |
| `PlacePlot` | Build mode places a building or sets down a moved one | `S_PlacePlot` | rubberduck 100 CC0 SFX #2 `sfx100v2_wood_hit_02` |
| `Plant` | Seeds are planted on a plot | `S_Plant` | Kenney RPG Audio `footstep04` |
| `Water` | The watering can waters a tile | `S_Water` | `Art/Audio/Water_Pour.wav`, cut from rubberduck `sfx100v2_loop_water_01` |
| `Harvest` | A grown crop is harvested, or an animal's wool or milk is collected | `S_Harvest` | Kenney Interface Sounds `pluck_002` |
| `Feed` | An animal or a pen is fed | `S_Feed` | rubberduck 80 CC0 RPG SFX `stones_01` (a rattle like a scoop of grain) |
| `PickUp` | An item pickup is collected, or build mode lifts a building to move it | `S_PickUp` | Kenney Interface Sounds `drop_002` |
| `Drop` | The player drops an item or puts an animal in a pen | `S_Drop` | Kenney RPG Audio `dropLeather` |
| `Buy` | A shop purchase succeeds | `S_Buy` | rubberduck 80 CC0 RPG SFX `item_coins_02` |
| `Sell` | A shop sale succeeds, or the shipping cart sells what's in it | `S_Sell` | Kenney RPG Audio `handleCoins` |
| `Coin` | A money pickup is collected, or an order is filled | `S_Coin` | rubberduck 80 CC0 RPG SFX `item_coins_01` |
| `PromptComplete` | A first-day prompt is finished (#57), or a milestone banner appears | `S_PromptComplete` | Kenney Interface Sounds `confirmation_002` |
| `UIClick` | A button or inventory slot is pressed, or the hotbar selection changes | `S_UIClick` | Kenney Interface Sounds `click_002` |
| `UIOpen` / `UIClose` | A panel or menu opens or closes | `S_UIOpen` / `S_UIClose` | Kenney Interface Sounds `maximize_008` / `minimize_008` |
| `UIError` | A held tool finds nothing to do, or a trade or order delivery is refused | `S_UIError` | Kenney Interface Sounds `error_005` |

Each asset's **Volume** evens out the clips (the interface sounds sit a little under the effects). Adjust it on the asset, not in code. To change a clip, import a new one into `Content/_Main/Audio/` and pick it in Farm Audio.

### Ambient loop

`S_AmbientFarm` (from `Art/Audio/Ambient_FarmBirdsWind.wav`) is a 54-second seamless loop made for this project. It is isaiah658's *Ambient Bird Sounds*, played twice, over Luke.RUSTLTD's synthesized `wind1`. The second pass is about a semitone higher with left and right swapped, so the birdsong doesn't repeat every 30 seconds. The end crossfades into the start. The asset loops and plays at volume 0.4.

### Source files

The raw clips are in `Art/ThirdParty/` (`Kenney/InterfaceSounds`, `Kenney/RPGAudio`, `Rubberduck`, `Isaiah658`, `LukeRUSTLTD`), next to each pack's licence. Only the clips the game plays are kept. The two files made for this project are in `Art/Audio/`:

- `Water_Pour.wav`: 1.2 s of `sfx100v2_loop_water_01` starting at 1.0 s, with a 60 ms fade-in and a 450 ms fade-out.
- `Ambient_FarmBirdsWind.wav`: the ambient loop above, 48 kHz stereo.

## Playing a sound from code

C++: `UFarmAudioSubsystem::PlayAtLocation(this, EFarmSound::Water, TileLocation);`
Blueprint: **Play At Location** (or **Play** for a non-positioned sound) under *Audio*.

## Volume

Each sound belongs to a channel: `Interface` for UI and prompt sounds, `Effects` for everything else, and `Ambient` for the loop. `Master` scales all of them. `SetChannelVolume(Channel, 0..1)` applies immediately, including to the ambient loop already playing. The settings menu (#55) saves these values.
