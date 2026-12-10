# NeedsConsumables

Bridge between NeedsSystem and the consumable interfaces: food items restore satiety. Disable it (or NeedsSystem) and food simply has no hunger effect.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/NeedsConsumables`, `Plugins/Consumables`, `Plugins/NeedsSystem`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Gameplay tags it defines

`Consumable.Food`

<!-- END GENERATED -->
