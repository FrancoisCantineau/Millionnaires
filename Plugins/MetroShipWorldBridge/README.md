# MetroShipWorldBridge

Holds metro lines during ShipWorld incidents that affect transit (power cuts) in the line's zone, and releases them when the last one resolves.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MetroShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Metro`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMetroShipWorldBridge` | PROJECT GLUE between Metro and ShipWorld. |

<!-- END GENERATED -->
