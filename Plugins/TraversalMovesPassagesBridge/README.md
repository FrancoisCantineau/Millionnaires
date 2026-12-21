# TraversalMovesPassagesBridge

Ducts own the body: while crawling in a Passages crawl space, no mantle, vault, ledge hang, ladder or slide (a slide that enters a duct stops there), and prone can be neither started nor left inside (`Traversal.Move.Prone` added to the crawl component's blocked actions). Climbing into a raised vent opening needs nothing: a mantle that only fits crouched does it. Disable it and the two features ignore each other.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TraversalMovesPassagesBridge`, `Plugins/GameplayCore`, `Plugins/Passages`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/TraversalMoves`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesPassagesBridge` | PROJECT GLUE between TraversalMoves and Passages. |

<!-- END GENERATED -->
