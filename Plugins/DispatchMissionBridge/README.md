# DispatchMissionBridge

One problem, two ways: send a team, or go in person.

- **Same problem.** Project Settings > Game > Dispatch and Missions pairs a team mission with a kind of
  incident. In the same zone, both fix the same thing. Sending the team before leaving sets the player's
  mission aside, and the board says who is on it (a mission of a campaign whose time runs out meanwhile gets its last chance). A team that comes back without fixing it gives the mission
  back. If the player fixes it first, the team turns around and counts it as done.
- **In person.** A supply run becomes a mission: get to the zone, bring units back, hand them over in the
  control room. A scouting offer becomes "get there". Both need the zone to exist in the level (a Zone Volume).
  Supply runs also need containers there, or supplies found on the way.
- A trip put off goes away: the Dispatch offers another one when it makes sense. A trip under way is saved.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchMissionBridge`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/ZoneResources`, `Plugins/ShipMission`, `Plugins/Dispatch`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchFieldSave` | Saves the field mission under way (global record "DispatchField"): it is not an asset, so the missions' own record cannot find it again. |
| `UDispatchMissionBridge` | One problem, two ways (Project Settings > Game > Dispatch and Missions): - Same problem: the repair a team can do and the mission the player can do are linked by kind of incident and zone. |

### Project Settings pages

| Class | |
|---|---|
| `UDispatchMissionSettings` | Project Settings > Game > Dispatch and Missions. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DispatchMission.Note.One`, `DispatchMission.Note.Team`, `DispatchMission.Objective.Bring`, `DispatchMission.Objective.Reach`, `DispatchMission.Radio.AlreadyDone`, `DispatchMission.Taken`, `DispatchMission.Why.AlreadyYours`, `DispatchMission.Why.Busy`, `DispatchMission.Why.NoWay`

### Gameplay tags it defines

`Mission.Field`, `Objective.Field.Bring`, `Objective.Field.Reach`

<!-- END GENERATED -->
