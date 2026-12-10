# AtmosphereShipWorldBridge

Connects the Atmosphere to the ship: scare commands make lamps sputter, black out or die in cascade and speakers glitch; standing far from any lit lamp feeds the tension (darkness).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/AtmosphereShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Atmosphere`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAtmosphereLightBridgeSubsystem` | The ship's lamps and speakers take part in the fear: - Atmosphere.Scare.LightSputter up to SputterCount lit lamps near the scare sputter; - Atmosphere.Scare.LightBlackout lit lamps near the scare die for a few seconds... |

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Intercom.Broadcast`, `Event.Threat.Disturb`

<!-- END GENERATED -->
