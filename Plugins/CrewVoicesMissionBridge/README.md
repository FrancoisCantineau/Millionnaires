# CrewVoicesMissionBridge

Tells CrewVoices where the player is (control room or not) and on which mission. Also fits the lines written in the missions
to who is there: said by someone dead, away or controlled by the player, they go to someone else; and from the second time a
mission is played, or once the player is another crew member, the crew finds other words in the book. The lines of the ship's
computer never change.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewVoicesMissionBridge`, `Plugins/ShipMission`, `Plugins/GameplayCore`, `Plugins/CrewVoices`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewVoicesMissionBridge` | Missions and the crew that follows them on the radio: - the player is home or away (the control room volume of the missions), the topic is the running mission; - a cue written for a crew member who cannot talk now (ou... |

<!-- END GENERATED -->
