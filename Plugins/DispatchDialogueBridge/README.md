# DispatchDialogueBridge

The Dispatch log on the radio (DialogueSystem Comms): the player hears the teams out while on a mission of
their own. Alerts and reports always go through; chatter is spaced out. A crew member without a speaker asset
talks under their own name. Settings: Project Settings > Game > Dispatch Voices.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchDialogueBridge`, `Plugins/GameplayCore`, `Plugins/DialogueSystem`, `Plugins/Dispatch`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchDialogueBridge` | The dispatch log on the radio (UCommsSubsystem): the player hears the teams out while on a mission of their own. |

### Project Settings pages

| Class | |
|---|---|
| `UDispatchVoicesSettings` | Project Settings > Game > Dispatch Voices: the dispatch log on DialogueSystem's radio. |

<!-- END GENERATED -->
