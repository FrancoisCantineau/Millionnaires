# InventoryConsumables

Bridge between InventorySystem and Consumables: a Consumable item fragment (effects to apply) and functions to use an item from an inventory slot. Disable it and items simply cannot be used.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/InventoryConsumables`, `Plugins/Consumables`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UQuickUseComponent` | One key to heal, to eat, to change the battery: uses the first item of the inventories whose effects carry the tag. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UQuickUseSubsystem` | Gives the player a Quick Use component. |

### Blueprint function libraries

| Class | |
|---|---|
| `UConsumableItemLibrary` | Uses consumable items from inventories: is it consumable, can it be used, use the item in a slot or the first item with an effect tag. |

### Gameplay tags it defines

`Action.Use.Battery`, `Action.Use.Food`, `Action.Use.Health`, `Consumable.Battery`, `Consumable.Food`, `Consumable.Health`, `Event.Consumable.Refused`, `Event.Consumable.Used`

<!-- END GENERATED -->
