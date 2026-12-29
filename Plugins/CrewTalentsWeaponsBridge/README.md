# CrewTalentsWeaponsBridge

The same gun is not the same in every hand: spread and reload time follow the crew member the player is, their fears, their injuries, their fatigue.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewTalentsWeaponsBridge`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/CrewTalents`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsWeaponsBridge` | PROJECT GLUE between CrewTalents and WeaponSystem: how the player's crew member handles the weapon in their hands. |

<!-- END GENERATED -->
