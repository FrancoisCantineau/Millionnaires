# RemoteOperationShipWorldBridge

Remote control stations, ports and radio relays lose power with their zone: a power cut drops the links through them until the power comes back.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RemoteOperationShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/RemoteOperation`, `Plugins/InventorySystem`  
**Engine plugins:** CableComponent, EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URemoteOperationShipWorldBridge` | PROJECT GLUE between RemoteOperation and ShipWorld. |

<!-- END GENERATED -->
