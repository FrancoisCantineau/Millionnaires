# TerminalsDispatchBridge

Dispatch on a terminal. Each offer opens a sheet (`UTerminalStep_DispatchFile`): the best team is already
ticked, the player changes who goes and what they carry, and sees what it does to the chances. "I'm going
myself" shows up when a player service is plugged in the Dispatch (`DispatchMissionBridge`).

The other pages are List entries: teams out, reports (unread ones blink), resources to ask for, what the
player can hand over, the armory. When no known place has a resource any more, asking for it offers to scout
farther. Command tags: `TerminalsDispatchTags.h`.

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

`Terminal.Command.Dispatch`, `Terminal.Command.Dispatch.Crew`, `Terminal.Command.Dispatch.Deposit`, `Terminal.Command.Dispatch.News`, `Terminal.Command.Dispatch.Offers`, `Terminal.Command.Dispatch.Recall`, `Terminal.Command.Dispatch.Report`, `Terminal.Command.Dispatch.Reports`, `Terminal.Command.Dispatch.Request`, `Terminal.Command.Dispatch.Send`, `Terminal.Command.Dispatch.Stores`, `Terminal.Command.Dispatch.Take`, `Terminal.Command.Dispatch.Teams`, `Terminal.Command.Dispatch.Urgent`

<!-- END GENERATED -->
