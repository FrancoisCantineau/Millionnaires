# TerminalsZeroGravityBridge

Terminal commands for gravity (Terminal.Command.Gravity.Off / Unstable / Normal / Toggle on an area tag, or the whole ship). Saved and applied again on load; a failing gravity generator still wins over a terminal order.

All game text keys (Project Settings > Game > Game Texts): `TerminalsZeroGravity.NoVolume`, `TerminalsZeroGravity.Normal`, `TerminalsZeroGravity.Off`, `TerminalsZeroGravity.Overridden`, `TerminalsZeroGravity.Status.Off`, `TerminalsZeroGravity.Status.On`, `TerminalsZeroGravity.Status.Unstable`, `TerminalsZeroGravity.Unstable`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsZeroGravityBridge`, `Plugins/GameplayCore`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`, `Plugins/Terminals`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsZeroGravityBridge` | PROJECT GLUE between Terminals and ZeroGravity: registers the gravity commands and re-applies what terminals switched after a level start or a load (gravity requests are not saved by ZeroGravity itself). |

### Gameplay tags it defines

`Terminal.Command.Gravity`, `Terminal.Command.Gravity.Normal`, `Terminal.Command.Gravity.Off`, `Terminal.Command.Gravity.Toggle`, `Terminal.Command.Gravity.Unstable`

<!-- END GENERATED -->
