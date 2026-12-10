# PlanetWeatherShipWorldBridge

Weather reaches the ship. Interference bursts make the `ALightBase` lamps near the player sputter or
blink out for a moment. Weather events can start ship incidents (Project Settings > Game > Planet
Weather - Ship > Incident Rules: weather kind, incident definition, chance, at start or at the peak,
zones, resolved with the weather or not). A rule without zones uses Ship World > Zones, and is skipped
if that list is empty too (never a whole-ship incident by accident).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlanetWeatherShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/PlanetWeather`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherShipWorldBridge` | Weather -> ship (both plugins enabled, nothing to place): - interference bursts (UPlanetWeatherSubsystem::OnGlitch) sputter / blink out the ALightBase lamps near the player; - weather events start incidents from Incid... |

### Project Settings pages

| Class | |
|---|---|
| `UPlanetWeatherShipWorldSettings` | Project Settings > Game > Planet Weather - Ship. |

<!-- END GENERATED -->
