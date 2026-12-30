# TerminalsMissionBridge

The mission dashboard on a terminal: missions waiting, how long their problem has lasted, take one, read the state of the running one.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsMissionBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/Terminals`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsMissionBridge` | Registers the mission commands in the terminals: the control room dashboard. |

### Gameplay tags it defines

`Terminal.Command.Mission`, `Terminal.Command.Mission.Drop`, `Terminal.Command.Mission.List`, `Terminal.Command.Mission.Report`, `Terminal.Command.Mission.Take`

<!-- END GENERATED -->
