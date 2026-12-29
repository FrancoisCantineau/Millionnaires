# MissionCampaign

Chains the FPS missions: problems open one after another on the ship clock, each with a window of time; going too late has a lasting cost and opens another problem further away, a patched-up repair breaks again. No game over. Data-driven and saved; what each problem does to the ship comes from effects given by bridges.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/MissionCampaign`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/ShipMission`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UMissionCampaignDefinition` | A whole campaign: the problems of the ship and their pace. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionCampaignSave` | Saves the campaign with SaveFramework, as the global record "MissionCampaign". |
| `UMissionCampaignSubsystem` | Chains the missions of a campaign (UMissionCampaignDefinition). |

### Project Settings pages

| Class | |
|---|---|
| `UMissionCampaignSettings` | Project Settings > Game > Mission Campaign. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`MissionCampaign.Holding`, `MissionCampaign.LastChance`, `MissionCampaign.Soon`, `MissionCampaign.VerySoon`

### Gameplay tags it defines

`Event.Campaign.Closing`, `Event.Campaign.LastChance`, `Event.Campaign.Lost`, `Event.Campaign.Opened`, `Event.Campaign.Relapsed`, `Event.Campaign.Succeeded`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Repair.Makeshift`

### Console commands

`campaign.lose`, `campaign.open`, `campaign.start`, `campaign.status`, `campaign.stop`

<!-- END GENERATED -->
