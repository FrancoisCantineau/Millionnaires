# BagScreenConsumablesBridge

Use a consumable from the bag screen: treat a wound, eat, change the battery. Says why when there is no need for it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/BagScreenConsumablesBridge`, `Plugins/GameplayCore`, `Plugins/Consumables`, `Plugins/InventorySystem`, `Plugins/InventoryConsumables`, `Plugins/BagScreen`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UBagScreenConsumablesBridge` | Adds "use" to the consumables of the bag (action Use). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Bag.Use`, `Bag.Use.Battery`, `Bag.Use.Food`, `Bag.Use.Health`, `Bag.Use.NotNeeded`

### Gameplay tags it defines

`Event.Consumable.Used`

<!-- END GENERATED -->
