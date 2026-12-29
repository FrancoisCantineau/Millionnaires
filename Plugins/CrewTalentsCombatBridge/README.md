# CrewTalentsCombatBridge

A nurse gets more out of a medkit, a soldier takes a blow better: wounds and healing of the crew member the player is.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewTalentsCombatBridge`, `Plugins/CombatCore`, `Plugins/CrewTalents`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsCombatBridge` | PROJECT GLUE between CrewTalents and CombatCore: damage taken and healing of the player's crew member, for weapons (UDamageStatic) as for bites, falls and medkits (UHealthLibrary::ChangeHealth). |

<!-- END GENERATED -->
