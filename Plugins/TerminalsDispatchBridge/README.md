# TerminalsDispatchBridge

Dispatch on a terminal: offers with the best team and its chances, send it, call a team back, ask for a resource, read the crew and the stores.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/Terminals`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsDispatchBridge` | Registers the Dispatch commands in the terminals: send the crew from the control room. |

### Gameplay tags it defines

`Terminal.Command.Dispatch`, `Terminal.Command.Dispatch.Crew`, `Terminal.Command.Dispatch.Offers`, `Terminal.Command.Dispatch.Recall`, `Terminal.Command.Dispatch.Request`, `Terminal.Command.Dispatch.Send`, `Terminal.Command.Dispatch.Stores`, `Terminal.Command.Dispatch.Teams`

<!-- END GENERATED -->
