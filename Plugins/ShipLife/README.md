# ShipLife

A living ship: a director plays small data-driven events (an announcement for a gala nobody attends, a phone ringing in an empty cabin, an elevator arriving empty, a hull impact, a steam leak) at hand-placed markers chosen by distance and visibility, filtered by the ship's state (tension, incidents, any tag) with weights, cooldowns and limits per run. Events are lists of instanced actions (sound, bus event, marker cue, spawn, state tag). Also readable documents and audio logs that can teach codes. Talks to the rest of the game through the event bus only.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/ShipLife`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AReadableDocument` | A note, a log on a tablet, a recorder: what happened here, in the words of those who were here. |
| `AShipLifeMarker` | A spot where the ship can come alive, placed by hand: alone (a sound source) or as a child Blueprint holding a phone, an elevator call panel, a vent grille. |

### Data assets to create

| Class | |
|---|---|
| `UShipLifeEventDefinition` | One small thing the ship does on its own. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShipLifeDirectorSubsystem` | Plays the living ship's small events. |
| `UShipLifeSubsystem` | What the living ship remembers across reloads (global record "ShipLife"), and the document UI hook. |

### Project Settings pages

| Class | |
|---|---|
| `UShipLifeSettings` | Project Settings > Game > Ship Life. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ShipLife.Prompt.Listen`, `ShipLife.Prompt.Read`, `ShipLife.Prompt.Stop`, `ShipLife.Prompt.Titled`

### Gameplay tags it defines

`Event.Document.Read`, `Event.ShipLife.Triggered`, `ShipLife.Marker`, `ShipLife.Marker.Cabin`, `ShipLife.Marker.Elevator`, `ShipLife.Marker.Hull`, `ShipLife.Marker.Music`, `ShipLife.Marker.Phone`, `ShipLife.Marker.Pipe`, `ShipLife.Marker.Screen`, `ShipLife.Marker.Vent`, `ShipLife.State`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Atmosphere`, `Event.Atmosphere.BuildUp`, `Event.Atmosphere.Lull`, `Event.Atmosphere.Peak`, `Event.Atmosphere.TensionChanged`, `Event.Incident.Active`, `Event.Incident.Escalated`, `Event.Incident.Query`, `Event.Incident.Resolved`, `Event.Incident.Triggered`, `Event.Knowledge.Learned`

### Console commands

`shiplife.list`, `shiplife.state`, `shiplife.trigger`

<!-- END GENERATED -->
