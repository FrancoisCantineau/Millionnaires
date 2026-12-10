# TerminalsAccessBridge

Terminal commands for access locks (Terminal.Command.Access.Unlock / Lock on a linked actor with a UAccessLockComponent), key items in the player's inventory act as badges on terminals, and codes known by the access system are known by the terminals.

All game text keys (Project Settings > Game > Game Texts): `TerminalsAccess.AlreadyOpen`, `TerminalsAccess.CannotLock`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsAccessBridge`, `Plugins/GameplayCore`, `Plugins/InventorySystem`, `Plugins/AccessControl`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/Terminals`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsAccessBridge` | PROJECT GLUE between Terminals and AccessControl: registers the handler and the badge provider above, and copies what the locks know (codes from notes, voice logs) into the terminals after a load (live learning alread... |

### Gameplay tags it defines

`Terminal.Command.Access`, `Terminal.Command.Access.Lock`, `Terminal.Command.Access.Unlock`

<!-- END GENERATED -->
