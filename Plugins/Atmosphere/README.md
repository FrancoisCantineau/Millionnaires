# Atmosphere

Fear and ambience: a tension level fed by threats, events and darkness, with a build-up / peak / relax pacing; ambience zones with layered beds that react to tension, scares placed around the listener (behind, above, far away) with cooldowns; tension feedback on screen (vignette, grain, fringe, desaturation). Listens to the event bus only: works with any AI, any world.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Atmosphere`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UTensionFeedbackComponent` | Lets the player FEEL the tension on screen, subtly: the edges darken, grain and colour fringes creep in, colours drain. |

### Actors to place or subclass

| Class | |
|---|---|
| `AAmbienceZoneVolume` | A box of the level with its own soundscape (UAmbienceProfile). |

### Data assets to create

| Class | |
|---|---|
| `UAmbienceProfile` | The sound of one kind of place: crew corridor, luxury deck, engine room, flooded hold... |
| `UTensionProfile` | How fear builds and fades. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAmbienceDirectorSubsystem` | Plays the soundscape around the local player: - beds of the current ambience (zone volume, unpowered variant, script override or the default), crossfaded between zones, each layer following the tension; - scares at in... |
| `UTensionSubsystem` | The fear level of the local player, 0 (calm) to 1 (panic). |

### Project Settings pages

| Class | |
|---|---|
| `UAtmosphereSettings` | Project Settings > Game > Atmosphere. |

### Gameplay tags it defines

`Atmosphere.Scare`, `Atmosphere.Scare.LightBlackout`, `Atmosphere.Scare.LightCascade`, `Atmosphere.Scare.LightSputter`, `Atmosphere.Scare.SpeakerGlitch`, `Atmosphere.Tension.Calm`, `Atmosphere.Tension.Panic`, `Atmosphere.Tension.Tense`, `Atmosphere.Tension.Uneasy`, `Event.Atmosphere`, `Event.Atmosphere.BuildUp`, `Event.Atmosphere.Lull`, `Event.Atmosphere.Peak`, `Event.Atmosphere.Scare`, `Event.Atmosphere.TensionChanged`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

<<<<<<< HEAD
`Event.Crew.Taken`, `Event.Gravity.Lost`, `Event.Gravity.Warning`, `Event.Incident.Escalated`, `Event.Incident.Resolved`, `Event.Incident.Triggered`, `Event.Loot.Opened`, `Event.Mission.PressureRaised`, `Event.Nest.CreatureSpawned`, `Event.Nest.Destroyed`, `Event.Nest.Discovered`, `Event.Passage.Sealed`, `Event.Passage.Stuck`, `Event.Sabotage.Committed`, `Event.Service.Malfunction`, `Event.Threat.Attack`, `Event.Threat.Disturb`, `Event.Threat.Frozen`, `Event.Threat.Hunting`, `Event.Threat.Lost`, `Event.Threat.Moved`, `Event.Threat.Noticed`, `Event.Threat.Reappeared`, `Event.Threat.Seen`, `Event.Weather.Glitch`, `Event.Weather.Strike`
=======
`Event.Crew.Taken`, `Event.Gravity.Lost`, `Event.Gravity.Warning`, `Event.Growth.BreachOpened`, `Event.Growth.HeartDestroyed`, `Event.Growth.Regrown`, `Event.Growth.Spread`, `Event.Incident.Escalated`, `Event.Incident.Resolved`, `Event.Incident.Triggered`, `Event.Loot.Opened`, `Event.Mission.PressureRaised`, `Event.Passage.Sealed`, `Event.Passage.Stuck`, `Event.Sabotage.Committed`, `Event.Service.Malfunction`, `Event.Threat.Attack`, `Event.Threat.Disturb`, `Event.Threat.Frozen`, `Event.Threat.Hunting`, `Event.Threat.Lost`, `Event.Threat.Moved`, `Event.Threat.Noticed`, `Event.Threat.Reappeared`, `Event.Threat.Seen`, `Event.Weather.Glitch`, `Event.Weather.Strike`
>>>>>>> origin/claude/project-thread-so0kqb

### Console commands

`atmo.ambience.debug`, `atmo.scare`, `atmo.tension.add`, `atmo.tension.debug`, `atmo.tension.phase`

<!-- END GENERATED -->
