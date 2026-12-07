# Settings menu (#55)

Press **F10** in game to open or close the settings menu (Esc also closes it). The pause menu (#56) and main menu (#53) can open the same panel with `APlayerCharacter::ToggleSettings()`.

| Section | Settings |
| --- | --- |
| Audio | Master, Effects, Interface and Ambient volume, in 10% steps |
| Graphics | Quality preset (Low to Cinematic), window mode, resolution, frame rate limit (30/60/120/144/unlimited), VSync |
| Controls | Reference list of the current keys. Rebinding is not available yet. |

Every change applies immediately. Settings are saved to `Saved/Config/<Platform>/GameUserSettings.ini` when the menu closes, and **Reset to defaults** restores everything (volumes: 100%, ambient 80%).

## How it is wired

- `UFarmGameUserSettings` extends the engine's `UGameUserSettings` with the four volume channels. `Config/DefaultEngine.ini` registers it with `GameUserSettingsClassName=/Script/AnimalFarm.FarmGameUserSettings`. Without that line the menu shows a notice instead of the options.
- `UFarmAudioSubsystem` (#58) reads the saved volumes when a game world starts, and the menu pushes changes to it with `ApplyAudio`.
- `USettingsWidget` is built in C++ like the other panels, so no Widget Blueprint is needed.
