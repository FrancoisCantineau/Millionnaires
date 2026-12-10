# PassagesShortcutsBridge

A grille, hatch or chute with a Link Tag unlocks that shortcut when it opens; a shortcut unlocked elsewhere (mission reward, script) opens the passages carrying its tag.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PassagesShortcutsBridge`, `Plugins/ShipShortcuts`, `Plugins/GameplayCore`, `Plugins/SaveFramework`, `Plugins/Passages`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPassagesShortcutsBridge` | PROJECT GLUE between Passages and ShipShortcuts: - a hatch or chute whose LinkTag is set unlocks that shortcut when it becomes passable (grille kicked out, hatch unscrewed, chute unlocked); - a shortcut unlocked anywh... |

<!-- END GENERATED -->
