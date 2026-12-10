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
| `UConsumableItemLibrary` | Uses consumable items from inventories: is it consumable, can it be used, use the item in a slot or the first item with an effect tag. |

<!-- END GENERATED -->
