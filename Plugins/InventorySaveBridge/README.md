# InventorySaveBridge

Saves the inventories of every persistent actor (player, body, companion) and the contents and lock of the placed item containers. Items are saved by asset path.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/InventorySaveBridge`, `Plugins/SaveFramework`, `Plugins/InventorySystem`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInventorySaveComponent` | Saves every UInventoryComponent of its owner through the owner's UPersistentActorComponent. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UItemContainerSaveSubsystem` | Saves the contents and the lock of every AItemContainer placed in the levels (record "ItemContainers"). |

<!-- END GENERATED -->
