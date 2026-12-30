# EndingsTerminalsBridge

The final decision on a terminal. In a page, one List entry is enough: command `Terminal.Command.Ending.Choices`, its `Link` is the name of
the place. It shows where things stand and what can be decided from there; when there is nothing, its own label.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/EndingsTerminalsBridge`, `Plugins/GameplayCore`, `Plugins/Terminals`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`, `Plugins/Endings`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UEndingsTerminalsBridge` | PROJECT GLUE: registers the commands of the final decision in the terminals. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`EndingTerminals.Held`, `EndingTerminals.Hours`, `EndingTerminals.Waiting`

### Gameplay tags it defines

`Terminal.Command.Ending`, `Terminal.Command.Ending.Choices`, `Terminal.Command.Ending.Choose`, `Terminal.Command.Ending.State`

<!-- END GENERATED -->
