# ItemSaveBridge

Saves the items lying in the levels: the ones picked up do not come back after a load, a half-taken stack keeps what is left, what the player dropped is still there.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ItemSaveBridge`, `Plugins/SaveFramework`, `Plugins/InventorySystem`, `Plugins/ItemSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UItemSaveSubsystem` | Saves every AItemActor lying in the levels (record "WorldItems"): picked up = gone for good, half-taken = what is left, dropped during the game = recreated where it was. |

<!-- END GENERATED -->
