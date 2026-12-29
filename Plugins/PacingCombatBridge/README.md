# PacingCombatBridge

A wounded player gets longer calms, and fewer things at once.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PacingCombatBridge`, `Plugins/PacingDirector`, `Plugins/GameplayCore`, `Plugins/CombatCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPacingCombatBridge` | Health <-> pacing: under WoundedRatio the player is under strain, all the more as health goes down: longer calms, fewer things at once. |

<!-- END GENERATED -->
