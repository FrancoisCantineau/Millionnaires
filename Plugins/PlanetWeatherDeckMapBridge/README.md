# PlanetWeatherDeckMapBridge

The ship map shows the weather (source `Weather`): one pin per forecast or running event on the room
or zone set in Project Settings > Game > Planet Weather - Map > Pin Anchor ("Info" while it is
coming, pulsing "Danger" while it runs; label = status, detail = description), and notes plus some
danger on the zones listed as exposed to the sky while an event runs.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlanetWeatherDeckMapBridge`, `Plugins/DeckMap`, `Plugins/GameplayCore`, `Plugins/PlanetWeather`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherDeckMapBridge` | Weather -> ship map: one pin per forecast or running event on PinAnchor ("Info" while forecast, "Danger" while it runs; label = status, detail = description), and notes + danger on ExposedZones while an event runs. |

### Project Settings pages

| Class | |
|---|---|
| `UPlanetWeatherDeckMapSettings` | Project Settings > Game > Planet Weather - Map. |

<!-- END GENERATED -->
