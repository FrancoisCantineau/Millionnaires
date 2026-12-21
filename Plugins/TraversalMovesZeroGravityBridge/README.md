# TraversalMovesZeroGravityBridge

Without gravity the floating controls win: a floating body (Zero Gravity Movement, response Float) does no traversal move, and losing gravity while on a ladder or hanging from a ledge lets go, so the body floats away. Lying down ends too. Clinging bodies keep their moves. Disable it and a ladder keeps its climber even without gravity.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TraversalMovesZeroGravityBridge`, `Plugins/GameplayCore`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`, `Plugins/TraversalMoves`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesZeroGravityBridge` | PROJECT GLUE between TraversalMoves and ZeroGravity: a body that floats (Zero Gravity Movement, response Float, in a weightless area) does no traversal move. |

<!-- END GENERATED -->
