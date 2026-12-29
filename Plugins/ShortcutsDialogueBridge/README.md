# ShortcutsDialogueBridge

Says the `Opened Line` of a shortcut on the radio when it opens, with the voice of its `Speaker`
(Project Settings > Game > Shortcut Voices).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ShortcutsDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShortcutsDialogueBridge` | PROJECT GLUE: says the Opened Line of a shortcut on the radio (UCommsSubsystem) when it opens. |

### Project Settings pages

| Class | |
|---|---|
| `UShortcutVoicesSettings` | Project Settings > Game > Shortcut Voices: who says the lines of the opened shortcuts. |

<!-- END GENERATED -->
