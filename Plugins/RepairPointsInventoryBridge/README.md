# RepairPointsInventoryBridge

The parts of a repair are items of the worker's inventories: counted on the prompt, used up when the work ends.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsInventoryBridge`, `Plugins/InventorySystem`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsInventoryBridge` | PROJECT GLUE between RepairPoints and InventorySystem: the parts of a repair (FRepairPart::Item) are item definitions, counted in all the inventories of the worker and taken from them. |

<!-- END GENERATED -->
