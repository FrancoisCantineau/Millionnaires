# PlanetWeatherFlashlightBridge

Interference bursts may make the player's flashlight flicker (`UFlashlightEquipmentComponent::Interfere`).
Tuning: `Chance`, `StrengthScale` in `DefaultGame.ini`, section `[/Script/PlanetWeatherFlashlightBridge.PlanetWeatherFlashlightBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlanetWeatherFlashlightBridge`, `Plugins/Flashlight`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/PlanetWeather`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherFlashlightBridge` | Weather -> flashlight: an interference burst may make the player's flashlight flicker (UFlashlightEquipmentComponent::Interfere). |

<!-- END GENERATED -->
