# ZeroGravityCombatBridge

Hard impacts in zero gravity hurt: slamming into a wall while floating, or landing from high when gravity comes back (`Event.Gravity.Impact`, turned into health loss through `UHealthLibrary`). Formula and values in `DefaultGame.ini`, section `[/Script/ZeroGravityCombatBridge.ZeroGravityCombatBridge]`. Disable it and impacts never hurt.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ZeroGravityCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZeroGravityCombatBridge` | PROJECT GLUE between ZeroGravity and CombatCore: every Event.Gravity.Impact (a body slamming into a wall while floating, or landing hard when gravity comes back) costs health: damage = DamageAtThreshold + (impact spee... |

<!-- END GENERATED -->
