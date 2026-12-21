# TraversalMovesCombatBridge

Falls hurt: every `Event.Traversal.HardLanding` (a fall faster than the Traversal Moves component's `HardLandingSpeed`, already softened by a roll) costs health through `UHealthLibrary`. Formula and values in `DefaultGame.ini`, section `[/Script/TraversalMovesCombatBridge.TraversalMovesCombatBridge]`. Disable it and falls are only heard, never felt.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TraversalMovesCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/TraversalMoves`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesCombatBridge` | PROJECT GLUE between TraversalMoves and CombatCore: falls hurt. |

<!-- END GENERATED -->
