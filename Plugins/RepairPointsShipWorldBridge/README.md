# RepairPointsShipWorldBridge

A repair point is broken while a ship incident of its Problem Tag lasts in its Zone; repairing it resolves the incident (power back, alarm off).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/RepairPoints`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsShipWorldBridge` | PROJECT GLUE between RepairPoints and ShipWorld, for the points that have a Problem Tag: - broken while an incident of that kind lasts in their Zone (sub-zones included; no Zone = anywhere); - once repaired, those inc... |

<!-- END GENERATED -->
