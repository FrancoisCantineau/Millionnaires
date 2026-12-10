# InventoryConsumables

Bridge between InventorySystem and Consumables: a Consumable item fragment (effects to apply) and functions to use an item from an inventory slot. Disable it and items simply cannot be used.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/InventoryConsumables`, `Plugins/Consumables`, `Plugins/InventorySystem`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Blueprint function libraries

| Class | |
|---|---|
| `UConsumableItemLibrary` | Uses a consumable item from an inventory slot: runs its consumable effects, then removes one from the stack. |

<!-- END GENERATED -->
