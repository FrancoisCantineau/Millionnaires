# ShipShortcuts

Shortcuts unlocked once and kept: one-way doors, ladder hatches, metro gates. Saved through SaveFramework (global record "Shortcuts").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/ShipShortcuts`, `Plugins/GameplayCore`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UShortcutComponent` | Makes an actor a shortcut that is opened once and stays open (saved). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShortcutSubsystem` | Event bus (GameplayCore): - publishes Event.Shortcut.Unlocked (shortcut tag in AdditionalTags) when one opens; - listens to Event.Shortcut.UnlockRequested: any system (mission reward, orchestrator, dialogue) opens a s... |

### Gameplay tags it defines

`Event.Shortcut.UnlockRequested`, `Event.Shortcut.Unlocked`

<!-- END GENERATED -->
