# BagScreenItemsBridge

Put down things from the bag screen, one or the whole pile. They lie in front of the player and can be picked up again.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/BagScreenItemsBridge`, `Plugins/GameplayCore`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/ItemSystem`, `Plugins/BagScreen`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UBagScreenItemsBridge` | Adds "put down" to the items of the bag (actions Drop and DropAll), last. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Bag.Drop`, `Bag.Drop.All`, `Bag.Drop.Done`, `Bag.Drop.Failed`, `Bag.Drop.One`

<!-- END GENERATED -->
