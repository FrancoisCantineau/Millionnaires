# TerminalsPassagesBridge

Terminal commands for passages (Terminal.Command.Passages.*): call an elevator, seal or unseal the bulkheads of a zone, override a bulkhead, open a passage. Live status in the menu (floor, moving, stuck, sealed, no power).

All game text keys (Project Settings > Game > Game Texts): `TerminalsPassages.Called`, `TerminalsPassages.NoPower`, `TerminalsPassages.Override`, `TerminalsPassages.Sealed`, `TerminalsPassages.Status.Floor`, `TerminalsPassages.Status.Moving`, `TerminalsPassages.Status.Open`, `TerminalsPassages.Status.Sealed`, `TerminalsPassages.Status.Stuck`, `TerminalsPassages.StillSealed`, `TerminalsPassages.Stuck`, `TerminalsPassages.Unsealed`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsPassagesBridge`, `Plugins/GameplayCore`, `Plugins/Passages`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/Terminals`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsPassagesBridge` | PROJECT GLUE between Terminals and Passages: registers the handler above. |

### Gameplay tags it defines

`Terminal.Command.Passages`, `Terminal.Command.Passages.Bulkhead.Open`, `Terminal.Command.Passages.Elevator.Call`, `Terminal.Command.Passages.Open`, `Terminal.Command.Passages.Seal`, `Terminal.Command.Passages.Unseal`

<!-- END GENERATED -->
