# TerminalsShortcutsBridge

Terminal command `Terminal.Command.Shortcut.List`, for a List entry: one line per shortcut the player knows, with its
state. Open a line to read where it goes and how to open it. Used by the control room dashboard
(`Content/Python/missions_content.py`). Game texts: `TerminalsShortcuts.*`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsShortcutsBridge`, `Plugins/GameplayCore`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Terminals`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsShortcutsBridge` | Registers the shortcut commands in the terminals. |

### Gameplay tags it defines

`Terminal.Command.Shortcut`, `Terminal.Command.Shortcut.Info`, `Terminal.Command.Shortcut.List`

<!-- END GENERATED -->
