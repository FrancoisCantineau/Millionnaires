# RemoteOperationCombatBridge

While someone drives a remote machine (`Event.Remote.Linked`), their body's GAS health is watched: any loss (creature, fall, fire) yanks the controller's cable (`URemoteOperatorComponent::NotifyBodyHit`) and the view snaps back to the body. Disable it and only engine damage (Apply Damage) does it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RemoteOperationCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/RemoteOperation`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`  
**Engine plugins:** CableComponent, EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URemoteOperationCombatBridge` | PROJECT GLUE between RemoteOperation and CombatCore: while someone drives a remote machine (Event.Remote.Linked), their body's health is watched; any loss (creature, fall, fire) yanks the cable (URemoteOperatorCompone... |

<!-- END GENERATED -->
