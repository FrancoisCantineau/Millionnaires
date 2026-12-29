# RecoveryCombat

Death does not end the game: the death behaviour 'Wake Up (recovery)' starts the PlayerRecovery black-out, then revives the character (ragdoll off, death ability cancelled, part of the health back) at the recovery point.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RecoveryCombat`, `Plugins/CombatCore`, `Plugins/PlayerRecovery`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewRelayHealth` | A hurt crew member takes over hurt: after a relay, the new pawn's health follows the roster's (never under MinHealth01: taking over someone dying is no second chance). |

<!-- END GENERATED -->
