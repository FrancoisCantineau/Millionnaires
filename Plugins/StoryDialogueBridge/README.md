# StoryDialogueBridge

Says the `Spoken` lines of a fragment on the radio when it is found by its trigger, with the voice of each speaker (Project Settings >
Game > Story Voices). A line without a known speaker has no name: an old loudspeaker.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StoryDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/StoryArchive`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStoryDialogueBridge` | PROJECT GLUE: says the Spoken lines of a fragment on the radio (UCommsSubsystem) when it is presented. |

### Project Settings pages

| Class | |
|---|---|
| `UStoryVoicesSettings` | Project Settings > Game > Story Voices: who says the spoken fragments. |

<!-- END GENERATED -->
