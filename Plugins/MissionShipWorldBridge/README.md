# MissionShipWorldBridge

Plays mission cues in the ship (voice lines on the zone speakers, power cuts and restores as ShipWorld incidents) and links missions to incidents: an incident offers or starts its mission, a mission success resolves its incident.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MissionShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/ShipMission`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionShipWorldBridge` | PROJECT GLUE between ShipMission and ShipWorld. |

### Project Settings pages

| Class | |
|---|---|
| `UMissionShipWorldBridgeSettings` | Project Settings > Game > Missions and Incidents. |

<!-- END GENERATED -->
