# Consumables

Consumable effects: effect base class (UConsumableEffect), effect lists (UConsumableConfig), context and result types. No dependency on inventory: food, medkits, batteries define their effects here, inventory use goes through the InventoryConsumables bridge.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Consumables`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UConsumableConfig` | Configuration asset for consumable items Reference this from your DataTable instead of inline effects |

### Interfaces to implement

| Class | |
|---|---|
| `IConsumableInterface` | Interface for consumable items that can be used/consumed |

<!-- END GENERATED -->
