# Seasons and weather

The farm goes through the year: four seasons that change how fast crops grow, and daily weather that can water the fields for you or shut them down for winter.

![Spring](images/season-spring.png)
![Autumn](images/season-autumn.png)
![Winter, snowing](images/season-winter.png)
![Rain](images/weather-rain.png)

## The calendar

- A year has four seasons, each `Farm.SeasonLength` days long (console variable, default 7: a 28-day year). Day 1 is the first day of spring.
- The season comes from the day number, so it needs no save data of its own.
- The HUD's day box shows the season, the day of the season and today's weather under the clock ("Spring 3 · Rain").
- The new-day banner leads with what the day means: a new season ("Summer is here: crops grow faster") or the weather ("Rain today: the crops water themselves").

![The first morning of summer](images/season-banner.png)

| Season | Crop growth | Weather (sunny / cloudy / rain / storm / snow, %) | Look |
| --- | --- | --- | --- |
| Spring | ×1 | 45 / 25 / 25 / 5 / 0 | Fresh green |
| Summer | ×1.25 | 65 / 15 / 12 / 8 / 0 | Warm, dry grass |
| Autumn | ×0.75 | 35 / 30 / 28 / 7 / 0 | Golden grass, trees start to thin |
| Winter | none outdoors (hardy crops slowly) | 30 / 30 / 0 / 0 / 40 | Snow on the ground, bare trees |

## Weather

Each morning, before anything else hears of the new day, the weather is rolled from the season's chances. The roll is seeded by the day, so a given day always gets the same weather. The first day of a new farm is always sunny.

- **Rain and storms** water every planted crop for as long as they last: crops stay topped up without the watering can or sprinklers. The ground darkens and turns glossy as it soaks, and dries out slowly afterwards.
- **Storms** are heavier rain with lightning flashes.
- **Snow** only falls in winter. It covers the ground fully; the rest of winter leaves a patchy cover.
- **Cloud, rain, storms and snow** dim and cool the light. The day cycle dims the sun and sky light, and a post-process grade greys the view, since auto exposure would otherwise brighten the dimmer lights straight back.

## Crops through the year

- The tile grid reads the season's growth speed each update (`ATileGrid::GetCropGrowthSpeed`). Water is used at the normal rate, so a faster season gets more growth out of the same watering.
- In winter, crops outdoors grow at their own `WinterGrowth` (`DT_CropGrowth`). Wheat lies dormant: it neither grows nor uses up its water, and picks up where it left off in spring. Carrots (30%) and potatoes (25%) are hardy and keep growing slowly. You can still plant and water.
- Animals, orders and shipping carry on as normal all year.

## Greenhouse

A greenhouse lets every crop grow through winter at full speed.

![A greenhouse in winter beside an outdoor field sown the same morning](images/greenhouse-winter.png)
![Inside the greenhouse](images/greenhouse-inside.png)

- **Getting one:** buy the Greenhouse Blueprint at the shop ($350, after 30 tiles cleared and $600 earned), then place it in build mode. It's 4 × 3 tiles and costs 40 wood and 30 stone.
- **Inside:** the floor is farmland. Walk in through the doorway at one end, then plant, water and harvest as in any field. Sprinklers and farmhands work there too; farmhands walk in by the door.
- **Growth:** crops inside grow at least at spring's speed all year, faster in summer (`ATileGrid::GetCropGrowthSpeed`).
- **Shelter:** the roof keeps the weather out. Rain doesn't water crops inside, so they need the watering can or a sprinkler all year. No snow settles on the floor and no rain or snow falls inside.
- **Removing and moving:** it can't be taken down while crops grow inside. It can be moved, crops and all.
- **How it works:** `AFarmGreenhouse` (`Buildings/`) is the model: a white frame and glass panes on two instanced meshes. They block pawns and the navmesh but not the camera or look traces. Its plot is a farmland plot with `BuildingType = Greenhouse`, saved with the grid. `ATileGrid::SetUnderGlass` marks it and redraws the floor with the ground material's `Sheltered` parameter on, which turns off snow and wetness. `AFarmPrecipitation` hides drops under any greenhouse's `GetShelter` box.
- **Showcase:** `Farm.Showcase Greenhouse quit` takes the screenshots above.
- **Tests:** `AnimalFarm.Greenhouse.HardyCrops`, `.Growth` and `.Placement`.

## How it works

- `UFarmWeatherSubsystem` (`Source/AnimalFarm/Public/Environment/`) is a world subsystem in game and PIE worlds, beside the day cycle. `UFarmDayCycleSubsystem::StartNewDay` calls its `StartDay` first, then moves the animals on, then fires `OnNewDay`.
- Static helpers give the calendar for any day: `SeasonOfDay`, `DayOfSeason`, `YearOfDay`, `SeasonGrowth`, `RollWeather`.
- `OnWeatherChanged` (BlueprintAssignable) fires with the weather and season whenever the weather is set.
- Looks go through the material parameter collection `MPC_FarmWeather` (`Content/_Main/Environment/Weather/`): `SeasonTint`, `Snow`, `Wetness` and `LeafDrop`. They ease towards each new value (the season over a few seconds, wet ground over a minute, drying over five).
  - `M_Ground` tints the grass by the season where the instance's `SeasonAmount` is 1 (the wild and pasture grounds), and darkens it when wet. It then lays noise-broken snow over it.
  - `M_Foliage` tints plants by the season. Leaves whose instance has `DropsLeaves` set (the two trees) thin out in autumn and fall in winter.
- `AFarmPrecipitation` draws the rain or snow: one instanced mesh of camera-facing streaks or flakes (`M_Precipitation`) in a box that follows the player, moved down each frame and wrapped back to the top. It carries the overcast post-process too. The subsystem spawns it when play begins.

## Saving

The save stores today's weather (format 9, see `saving.md`). A slot from an older format rolls the saved day's weather again when it loads.

## Console commands

- `Farm.SeasonLength <days>`: days in each season.
- `Farm.SetWeather <Sunny|Cloudy|Rain|Storm|Snow>`: changes today's weather.
- `Farm.SetDay <day>`: jumps to a day, and so its season, without starting it, and rolls its weather.
- `Farm.Showcase Seasons quit`: the screenshots above (development builds).

## Tests

`AnimalFarm.Weather.*` (`Source/AnimalFarm/Private/Tests/WeatherTests.cpp`):
- `Calendar`: seasons, days of the season and years.
- `Roll`: the weather is repeatable, it never rains in winter, it only snows in winter, and the chances roughly hold.
- `DayStart`: each new morning rolls its day's weather, and storms dim the sun.
- `Crops`: rain waters crops, summer grows them faster, and winter pauses them without using their water.
