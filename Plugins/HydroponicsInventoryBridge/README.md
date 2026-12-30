# HydroponicsInventoryBridge

What the player picks becomes items (`ProduceItems`); what does not fit stays in the zone. Compost and spoiled food carried in the bag feed the farm at its panel (`CompostItems`).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/HydroponicsInventoryBridge`, `Plugins/InventorySystem`, `Plugins/Hydroponics`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsInventoryBridge` | PROJECT GLUE between Hydroponics and InventorySystem: what is harvested goes in the bag of the harvester (as much as fits), and spoiled food carried feeds the crops. |

### Project Settings pages

| Class | |
|---|---|
| `UHydroponicsInventorySettings` | Project Settings > Game > Hydroponics: Inventory. |

<!-- END GENERATED -->
