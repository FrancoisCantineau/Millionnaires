# OrganicGrowthShortcutsBridge

When the growth eats a breach open, every link tag of the breach under `Shortcut` is unlocked like any shortcut: saved, shown on the map, read by quests and by placed shortcut components. A dead end becomes a way through, because the ship itself made a hole.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthShortcutsBridge`, `Plugins/GameplayCore`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/OrganicGrowth`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthShortcutsBridge` | PROJECT GLUE between OrganicGrowth and ShipShortcuts: when the growth eats a breach open (Event.Growth.BreachOpened), every link tag of the breach under "Shortcut" is unlocked (UShortcutSubsystem::UnlockShortcut): sav... |

<!-- END GENERATED -->
