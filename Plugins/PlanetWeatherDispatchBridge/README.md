# PlanetWeatherDispatchBridge

The radio suffers from the weather. Forecasts and starts are written on the dispatch log. Every
team out while an event with `Interference`, `Agitation` or `Debris` runs (or sent out during it)
hears static once (game texts `PlanetWeather.Dispatch.Static.1`, `.2`... with `{Agent}` and `{Event}`),
loses some success chance and gains some stress, in proportion to the strongest of those channels.
Tuning: `MaxSuccessPenalty`, `MaxStress`, `bLogForecasts` in `DefaultGame.ini`, section
`[/Script/PlanetWeatherDispatchBridge.PlanetWeatherDispatchBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlanetWeatherDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/PlanetWeather`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherDispatchBridge` | Weather -> Dispatch: - forecasts and starts are written on the dispatch log (system lines); - each team out while an event that brings Interference, Agitation or Debris runs (or sent out during it) hears static on the... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PlanetWeather.Dispatch.Static.`

<!-- END GENERATED -->
