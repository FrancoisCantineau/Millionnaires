# ItemSystem

World pickups: an actor holding a UItemDefinition that goes into the interactor's inventories when interacted with. Bridge between InventorySystem and InteractionContracts.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ItemSystem`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AItemActor` | An item lying in the world. |

### Project Settings pages

| Class | |
|---|---|
| `UItemSystemSettings` | Project Settings > Game > Item System. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Item.Pile`, `Item.Unknown`

### Gameplay tags it defines

`Event.Item.Dropped`, `Event.Item.NoRoom`

<!-- END GENERATED -->
