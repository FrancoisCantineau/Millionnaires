# ProvisionsShipWorldBridge

A cold zone without power, or with a cooling incident (`CoolingIncidents`), no longer keeps food cold.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ProvisionsShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Provisions`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UProvisionsShipWorldBridge` | PROJECT GLUE between Provisions and ShipWorld: a power cut or a cooling failure in the zone of a cold store breaks the cold chain until it is repaired. |

### Project Settings pages

| Class | |
|---|---|
| `UProvisionsShipWorldSettings` | Project Settings > Game > Provisions: Ship World. |

<!-- END GENERATED -->
