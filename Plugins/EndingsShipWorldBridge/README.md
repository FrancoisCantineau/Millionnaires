# EndingsShipWorldBridge

"New game" at the end of an epilogue starts one with the save manager of the ship. Without it, the epilogue only goes back to the game.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/EndingsShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Endings`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UEndingsShipWorldBridge` | PROJECT GLUE: "New game" at the end of the epilogue starts one with UMillionnaireSaveManager. |

<!-- END GENERATED -->
