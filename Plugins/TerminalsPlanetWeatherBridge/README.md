# TerminalsPlanetWeatherBridge

The interference channel of the planet weather blurs every terminal (garbled text, random signal loss) and each interference burst drops the signal for its duration. Uses its own signal source, so ship incidents still apply on top.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsPlanetWeatherBridge`, `Plugins/PlanetWeather`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/Terminals`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsPlanetWeatherBridge` | Weather -> terminals. |

<!-- END GENERATED -->
