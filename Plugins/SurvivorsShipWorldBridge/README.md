# SurvivorsShipWorldBridge

Deal condition 'Power on in a zone': a survivor in the dark asks the player to bring the power back before it pays. Survivors' intercoms are dead during a power cut of their zone: nobody can answer.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/SurvivorsShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Survivors`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USurvivorsShipWorldBridge` | PROJECT GLUE between Survivors and ShipWorld: survivors' intercoms (ASurvivorIntercom with a Zone) lose power during a power cut of their zone. |

<!-- END GENERATED -->
