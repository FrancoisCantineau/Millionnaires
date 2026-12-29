# TerminalsProvisionsBridge

Terminal commands: `Terminal.Command.Food.Alert`, `.Status`, `.Rations`, `.SetRations`. Texts can be replaced with the keys below.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsProvisionsBridge`, `Plugins/GameplayCore`, `Plugins/Provisions`, `Plugins/SaveFramework`, `Plugins/Terminals`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsProvisionsBridge` | Registers the food commands in the terminals. |

### Gameplay tags it defines

`Terminal.Command.Food`, `Terminal.Command.Food.Alert`, `Terminal.Command.Food.Rations`, `Terminal.Command.Food.SetRations`, `Terminal.Command.Food.Status`

<!-- END GENERATED -->
