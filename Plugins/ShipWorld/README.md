# ShipWorld

The ship / metro world: procedural rooms (map generator), lights, music broadcast, incidents, and the world state save (train + rooms). The metro itself is the standalone Metro plugin (glue: MetroShipWorldBridge).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `ULightBaseComponent` | Drives a lamp's light components and emissive meshes from a light config: on, off, flicker, power cuts. |

### Actors to place or subclass

| Class | |
|---|---|
| `ABaseDoorSlot` | A door position on a room of the map generator: where two rooms connect, with its door and zone types. |
| `ABaseMapGenerator` | Builds a map from room data assets by connecting their door slots (procedural layout, kept as an example). |
| `ABaseRoomData` | A room placed by the map generator: its bounds, door slots and zone. |
| `ALightBase` | A ship lamp actor: light components plus emissive meshes driven by ULightBaseComponent and the zone's power. |
| `AMusicSpeaker` | A physical speaker with three independent, layered audio channels, each on its own AudioComponent, in increasing priority: - Music (AudioComp) — looping background music, follows the player like the others, gated by U... |
| `AShipAlarm` | A rotating beacon and a klaxon that react to the incidents of their zone. |
| `AShipDoor` | Sliding ship door. |
| `AShipElevator` | Elevator: a cabin moving between stops in a shaft, with landing doors. |
| `AShipPointLamp` | Same as AShipSpotLamp with an omnidirectional light (cabins, wall lamps, emergency beacons). |
| `AShipPowerPanel` | A power panel of the ship (station control post, deck breaker...). |
| `AShipSpotLamp` | Ship lamp with its light built in: a spot under the lamp mesh, already wired to ALightBase (flicker, power cuts, emergency mode). |

### Data assets to create

| Class | |
|---|---|
| `UGeneratorSettingsDataAsset` | Settings of the map generator: room pool (weights, max occurrences), first room, room count, zones and floors. |
| `UIncidentDefinition` | A kind of ship problem, as data: what it is called on the dashboard, what it reaches (lights, doors, metro...), how it gets worse with the ship clock and what is announced. |
| `ULightConfigAsset` | A lamp's light settings, shared by every lamp using this asset. |
| `URoomDataAsset` | A room the map generator can place (FRoomStruct). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UIncidentDirector` | Makes the ship live on its own: from time to time (ship clock, Project Settings > Ship World > Incidents/Random) a problem from the RandomIncidents list appears in one of its zones, as long as the ship is not already... |
| `UIncidentManager` | Every live problem of the ship (power cuts, leaks, fires...), for the whole game. |
| `UMillionnaireSaveManager` | The game's save slot. |
| `UMusicBroadcastSubsystem` | Tracks whether the control-room PA system should currently be broadcasting music. |
| `UWorldStateSubsystem` | Ship / train state that must survive a save: the train and the procedurally spawned rooms. |

### Project Settings pages

| Class | |
|---|---|
| `UShipWorldSettings` | Project Settings > Game > Ship World. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ShipIncidents.WholeShip`, `ShipPowerPanel.Blocked`, `ShipPowerPanel.Powered`, `ShipPowerPanel.Repair`

### Gameplay tags it defines

`Event.Incident.Active`, `Event.Incident.Escalated`, `Event.Incident.Query`, `Event.Incident.Resolved`, `Event.Incident.Triggered`, `Incident.AffectsSystem.Door`, `Incident.AffectsSystem.Light`, `Incident.AffectsSystem.Power`, `Incident.AffectsSystem.Transit`, `Incident.Power`, `Incident.Severity.Critical`, `Incident.Severity.Major`, `Incident.Severity.Minor`

### Console commands

`ship.escalate`, `ship.incident`, `ship.incidents`, `ship.load`, `ship.newgame`, `ship.powercut`, `ship.powerrestore`, `ship.randomincident`, `ship.save`, `ship.saveinfo`

<!-- END GENERATED -->
