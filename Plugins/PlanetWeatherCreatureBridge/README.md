# PlanetWeatherCreatureBridge

Creatures feel the weather: the `Agitation` and `Darkness` channels add an aggression boost (key
`PlanetWeather`) to the creature threat director while they last. Tuning: `AgitationBoost`,
`DarknessBoost`, `MaxBoost` in `DefaultGame.ini`, section `[/Script/PlanetWeatherCreatureBridge.PlanetWeatherCreatureBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlanetWeatherCreatureBridge`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/GameplayCore`, `Plugins/LightSense`, `Plugins/EnemyAI`, `Plugins/PlanetWeather`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlanetWeatherCreatureBridge` | Weather -> creatures: while the Agitation channel is up (magnetic storm...) and while the sun is hidden (Darkness), the threat director's aggression gets a boost (key "PlanetWeather"). |

<!-- END GENERATED -->
