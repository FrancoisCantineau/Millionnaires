# RepairPointsShortcutsBridge

Give a repair point the tag of a shortcut (`Shortcut.*`) as Repair Tag:

- it is to repair as long as the shortcut is shut (parts and duration come from the recipe with the same tag);
- once repaired, the shortcut opens. With several points of the same tag in the level, all of them are needed;
- starting to work on it is enough for the player to know the shortcut.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsShortcutsBridge`, `Plugins/GameplayCore`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/RepairPoints`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsShortcutsBridge` | PROJECT GLUE between RepairPoints and ShipShortcuts, for the points whose Repair Tag is a shortcut (Shortcut.*): to repair while that shortcut is shut; repaired (all of them, if several points of the level have the ta... |

<!-- END GENERATED -->
