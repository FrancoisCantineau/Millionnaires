# HydroponicsZoneBridge

Ripe beds are the food stock of their zone. A bed that ripens adds to it, food taken from it empties beds. The stock no longer grows back by itself in a farm zone. Disabled: it does again.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/HydroponicsZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/Hydroponics`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsZoneBridge` | PROJECT GLUE between Hydroponics and ZoneResources: ripe crops are part of the stock of their zone. |

<!-- END GENERATED -->
