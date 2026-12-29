# CrewTalents

What makes each member of a group different: a job, talents, flaws, fears, passing injuries, experience and friendships, all in one data asset (UCrewTalentBook). Answers two questions for any member and any place: how good are they at this (GetStat), and what does it change to the chances of a team (GetTeamReasons). Knows no other gameplay system: bridges ask it. Saved, publishes Event.Crew.LevelUp and Event.Crew.Hurt.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CrewTalents`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UCrewTalentBook` | Everything about the characters of a group, in one place: easy to read, to balance, to replace. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsSubsystem` | Who is good at what, where, and with whom. |

### Project Settings pages

| Class | |
|---|---|
| `UCrewTalentsSettings` | Project Settings > Game > Crew Talents. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CrewTalents.Friends`, `CrewTalents.Rivals`

### Gameplay tags it defines

`Crew.Context.Alone`, `Crew.Context.Team`, `Crew.Stat.Aim`, `Crew.Stat.Carry`, `Crew.Stat.DamageTaken`, `Crew.Stat.Healing`, `Crew.Stat.ReloadSpeed`, `Crew.Stat.StressTaken`, `Crew.Stat.TravelSpeed`, `Crew.Stat.WorkSpeed`, `Event.Crew.Hurt`, `Event.Crew.LevelUp`

### Console commands

`crew.hurt`, `crew.talents`, `crew.xp`

<!-- END GENERATED -->
