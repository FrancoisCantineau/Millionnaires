# MissionSaveBridge

Saves the mission dashboard and the running mission (ShipMission) through SaveFramework (global record "Missions").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MissionSaveBridge`, `Plugins/SaveFramework`, `Plugins/ShipMission`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionSaveBridge` | Saves the missions (UMissionRunSubsystem: the dashboard and the running mission) with SaveFramework, as the global record "Missions". |

<!-- END GENERATED -->
