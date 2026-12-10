# PassagesShipWorldBridge

Ship incidents drive the passages: power cuts stop elevators and motorised bulkheads (a moving cabin can get stuck between floors), fires and incidents marked Bulkhead seal the bulkheads of their zone until resolved.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PassagesShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Passages`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPassagesShipWorldBridge` | PROJECT GLUE between ShipWorld and Passages, re-evaluated on every incident change and when passages appear (level streaming): - every passage that needs power is powered unless an incident affecting Power reaches its... |

### Project Settings pages

| Class | |
|---|---|
| `UPassagesShipWorldSettings` | Project Settings > Game > Passages Ship World Bridge. |

### Gameplay tags it defines

`Incident.AffectsSystem.Bulkhead`

<!-- END GENERATED -->
