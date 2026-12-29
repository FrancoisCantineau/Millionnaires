# CrewTalentsPlayerRecoveryBridge

The player has the talents of the crew member they are: tells CrewTalents who that is after each relay, a strong one carries a body faster, and whoever is carried home alive is hurt for a while and will not forget who did it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewTalentsPlayerRecoveryBridge`, `Plugins/PlayerRecovery`, `Plugins/GameplayCore`, `Plugins/CrewTalents`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsPlayerRecoveryBridge` | PROJECT GLUE between CrewTalents and PlayerRecovery: who the player is, how fast they carry a body, and what a rescue leaves behind (an injury for the one saved, a bond with the one who came). |

<!-- END GENERATED -->
