# DeckMapPassagesBridge

Passages show on the deck maps: a grille or chute opened reveals its link (ducts, shortcuts), a sealed bulkhead or a stuck / unpowered elevator blocks its link, and routes avoid it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapPassagesBridge`, `Plugins/Passages`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapPassagesBridge` | PROJECT GLUE between Passages and DeckMap. |

<!-- END GENERATED -->
