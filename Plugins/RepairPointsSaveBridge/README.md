# RepairPointsSaveBridge

Saves the work done on the repair points: progress, parts already used, points held for their group, and the ones that started broken and were repaired.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsSaveBridge`, `Plugins/SaveFramework`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsSaveSubsystem` | Saves the repair points placed in the levels (record "RepairPoints"). |

<!-- END GENERATED -->
