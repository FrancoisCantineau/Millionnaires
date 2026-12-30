# ZeroGravityWeaponsBridge

Firing while floating pushes the shooter backwards, opposite to where they aim. Every weapon gets a **Zero Gravity Recoil** component when it spawns (recoil from its damage and projectile count) unless its Blueprint already has one, which is where a weapon is tuned. Disable it and weapons have no recoil in zero gravity.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ZeroGravityWeaponsBridge`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UZeroGravityRecoilComponent` | On a weapon: each attack pushes its floating holder backwards, opposite to where it aims. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZeroGravityWeaponsBridge` | PROJECT GLUE between ZeroGravity and WeaponSystem: gives every weapon in the world a Zero Gravity Recoil component (unless its Blueprint has one), so firing while floating pushes you backwards. |

<!-- END GENERATED -->
