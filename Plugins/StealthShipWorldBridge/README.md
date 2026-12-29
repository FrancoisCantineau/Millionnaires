# StealthShipWorldBridge

Bridge: the hum of the ship covers quiet noises, zone by zone, and stops in a power cut. Stealth + ShipWorld.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StealthShipWorldBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/Stealth`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/ShipWorld`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStealthShipWorldBridge` | Ship <-> stealth: ventilation and machines hum where there is power, and cover the quiet noises. |

### Project Settings pages

| Class | |
|---|---|
| `UStealthShipSettings` | Project Settings > Game > Stealth: Ship. |

<!-- END GENERATED -->
