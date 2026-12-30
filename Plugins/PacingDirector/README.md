# PacingDirector

Paces a whole game: calm, rise, crest, calm again. Systems about to strike ask first (GameplayCore beats) and wait their turn, never longer than their limit; when nothing has happened for too long, it asks for something small. Knows none of the systems it paces.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/PacingDirector`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPacingDirectorSubsystem` | Paces a whole game: a calm, a rise, a crest, a calm again. |

### Project Settings pages

| Class | |
|---|---|
| `UPacingSettings` | Project Settings > Game > Pacing Director. |

### Gameplay tags it defines

`Event.Pacing.Calm`, `Event.Pacing.Crest`, `Event.Pacing.Nudge`, `Event.Pacing.Rising`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Apex.Manifested`, `Event.Campaign.Lost`, `Event.Crew.Recruited`, `Event.Crew.Relay`, `Event.Crew.Taken`, `Event.Gravity.Lost`, `Event.Growth.BreachOpened`, `Event.Growth.HeartDestroyed`, `Event.Incident.Escalated`, `Event.Incident.Triggered`, `Event.Mission.Succeeded`, `Event.Nest.CreatureSpawned`, `Event.Nest.Destroyed`, `Event.Nest.Discovered`, `Event.Passage.Stuck`, `Event.Player.KnockedOut`, `Event.Repair.Done`, `Event.Threat.Attack`, `Event.Threat.Noticed`

### Console commands

`pacing.debug`, `pacing.history`, `pacing.nudge`, `pacing.on`, `pacing.phase`, `pacing.status`

<!-- END GENERATED -->
