# CrewVoicesDialogueBridge

Puts what the crew says (CrewVoices) on the radio of DialogueSystem: subtitles, colours, voices when they exist. The lines
of an exchange follow each other; if one is cut or waits too long, the rest is dropped. Speakers and channel:
Project Settings > Game > Crew Voices on the Radio.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewVoicesDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/CrewVoices`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewVoicesDialogueBridge` | Says the exchanges of the crew on the radio (UCommsSubsystem). |

### Project Settings pages

| Class | |
|---|---|
| `UCrewVoicesRadioSettings` | Project Settings > Game > Crew Voices on the Radio. |

<!-- END GENERATED -->
