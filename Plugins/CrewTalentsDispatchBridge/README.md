# CrewTalentsDispatchBridge

Who is sent out matters: jobs, talents, fears, injuries and friendships change the chances, the time, the wounds, the stress and the haul of a Dispatch team; missions give experience, tie or untie bonds, and leave injuries that heal in a few days.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewTalentsDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/CrewTalents`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsDispatchBridge` | PROJECT GLUE between CrewTalents and Dispatch: installs the service above, gives experience, bonds and injuries after each mission, heals injuries with the time of the Dispatch, and tells the talents how tired and afr... |

### Project Settings pages

| Class | |
|---|---|
| `UCrewTalentsDispatchSettings` | Project Settings > Game > Crew Talents: Dispatch. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CrewTalentsDispatch.Friend`, `CrewTalentsDispatch.Log.Injured`, `CrewTalentsDispatch.Log.LevelUp`, `CrewTalentsDispatch.Rival`, `CrewTalentsDispatch.Title`

<!-- END GENERATED -->
