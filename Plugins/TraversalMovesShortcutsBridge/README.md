# TraversalMovesShortcutsBridge

A `Traversal Ladder Volume` listed in the Linked Actors of a shortcut is off until the shortcut opens: the folding
ladder cannot be climbed before it has dropped.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TraversalMovesShortcutsBridge`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/SaveFramework`, `Plugins/TraversalMoves`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesShortcutsBridge` | PROJECT GLUE: a Traversal Ladder Volume in the Linked Actors of a shortcut works once the shortcut is open. |

<!-- END GENERATED -->
