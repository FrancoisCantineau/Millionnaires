# NeedsCombat

Needs change health: a need stage (Need.Hunger.Starving...) drains or restores health on the ship clock (UNeedHealthEffectComponent). Disable it and needs no longer hurt.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/NeedsCombat`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/NeedsSystem`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UNeedHealthEffectComponent` | Applies health effects of the owner's needs (every UNeedComponent on the same actor). |

<!-- END GENERATED -->
