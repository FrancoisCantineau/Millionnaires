# MissionDialogueBridge

Says the subtitles of the mission cues on the radio (DialogueSystem Comms), with speakers mapped by id (Mara, the ship AI...).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MissionDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/ShipMission`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionDialogueBridge` | Says the subtitles of the mission cues on the radio (UCommsSubsystem), with the name of who talks. |

### Project Settings pages

| Class | |
|---|---|
| `UMissionVoicesSettings` | Project Settings > Game > Mission Voices: the lines of the mission cues on DialogueSystem's radio. |

<!-- END GENERATED -->
