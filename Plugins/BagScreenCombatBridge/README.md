# BagScreenCombatBridge

A hit closes the bag screen: the player gets the controls back at once.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/BagScreenCombatBridge`, `Plugins/CombatCore`, `Plugins/BagScreen`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UBagScreenCombatBridge` | Closes the bag as soon as its owner loses health at once: a hit, not hunger or a slow bleed. |

<!-- END GENERATED -->
