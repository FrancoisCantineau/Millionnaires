# MissionCampaignShipWorldBridge

Effect that starts or ends a ship incident when a mission of the campaign opens, succeeds or is lost. Random incidents wait while the campaign already keeps the player busy.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MissionCampaignShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/MissionCampaign`, `Plugins/ShipMission`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionCampaignShipWorldBridge` | PROJECT GLUE between MissionCampaign and ShipWorld: the effects that start and end incidents (see CampaignEffect_Incident.h), and random incidents that wait while the campaign keeps the player busy. |

### Project Settings pages

| Class | |
|---|---|
| `UMissionCampaignIncidentSettings` | Project Settings > Game > Mission Campaign and Incidents. |

<!-- END GENERATED -->
