# StoryTerminalsBridge

The file of the story on a terminal. In a page, two List entries are enough: `Terminal.Command.Story.Threads` (questions started, their
state, and "Put it together" when one can be answered) and `Terminal.Command.Story.Timeline` (every fragment found, oldest first).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StoryTerminalsBridge`, `Plugins/GameplayCore`, `Plugins/Terminals`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`, `Plugins/StoryArchive`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStoryTerminalsBridge` | PROJECT GLUE: registers the commands of the story in the terminals. |

### Gameplay tags it defines

`Terminal.Command.Story`, `Terminal.Command.Story.Deduce`, `Terminal.Command.Story.Read`, `Terminal.Command.Story.Thread`, `Terminal.Command.Story.Threads`, `Terminal.Command.Story.Timeline`

<!-- END GENERATED -->
