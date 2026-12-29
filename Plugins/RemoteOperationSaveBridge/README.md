# RemoteOperationSaveBridge

Saves the remote-controlled machines placed in the levels (spider drone, cart, androids): where they are, battery, damage, dock, lost or destroyed.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RemoteOperationSaveBridge`, `Plugins/SaveFramework`, `Plugins/RemoteOperation`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** CableComponent, EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URemoteMachineSaveSubsystem` | Saves every placed pawn with a Remote Operable component (record "RemoteMachines"). |

<!-- END GENERATED -->
