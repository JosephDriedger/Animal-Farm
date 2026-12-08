# Particle effects

Niagara effects play on key gameplay events. Like sounds (see `audio.md`), gameplay code asks for an effect by name (`EFarmEffect`), and the settings decide which Niagara system plays, so effects can be swapped without code.

| Effect | Plays when | Default system |
| --- | --- | --- |
| `ClearTile` | The hoe clears a tile or tills it into a field | `DirectionalBurst` |
| `Plant` | A seed is planted | `DirectionalBurst` (small) |
| `Water` | A crop is watered | `DirectionalBurst` |
| `Harvest` | The player or a farmhand harvests a crop or an animal's product | `RadialBurst` |
| `Feed` | An animal is fed | `RadialBurst` (small) |
| `CropRipe` | A crop finishes its last growth stage | `RadialBurst` (small) |

The defaults are the Niagara plugin's template systems (`/Niagara/DefaultAssets/Templates/Systems`): engine content under the Unreal Engine EULA, so the game has effects with no VFX assets of its own.

## Changing an effect

Open **Project Settings > Game > Farm Effects** (saved to `Config/DefaultGame.ini`). Each effect has:
- `System`: the Niagara system. Clear it to turn the effect off.
- `Scale`: the templates are sized for big scenes, and the farm's tiles are 1 m, so they run at 0.2–0.5.
- `HeightOffset`: how far above the ground it starts.

## From code or Blueprints

- `UFarmEffectsSubsystem::PlayAtLocation(WorldContext, Effect, Location)` (BlueprintCallable) plays an effect and returns its Niagara component. It does nothing outside a game world.
- `OnEffectPlayed` (BlueprintAssignable) fires after every effect with the effect, location and component, so a Blueprint can add a camera shake or tune the component.
- The subsystem listens to each tile grid's `OnCropStageChanged` for `CropRipe`, so the tile grid needs no effects code.

## Tests

`AnimalFarm.Effects.Settings` checks that every effect has a system that loads and a positive scale. `AnimalFarm.Farmhands.InGame` checks that a farmhand's harvest plays `Harvest`.
