# CrewRescue

Lost crewmates to find and hire: trapped in locked rooms, calling for help over the intercom, asking for something before joining (a medkit, food), then going back to the control room alone or escorted. A director places the run's lost crewmates at random rescue sites and hides each room's key in a container. Recruited crew are saved and announced on the event bus (Event.Crew.Recruited, Payload = profile) for Dispatch.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/CrewRescue`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `URecruitableCrewComponent` | Makes any pawn a lost crewmate the player can hire. |

### Actors to place or subclass

| Class | |
|---|---|
| `ACrewRescueDirector` | Places this run's lost crewmates (one per level). |
| `ACrewRescueSite` | A place where a lost crewmate can be this run: placed by hand in a closed room (pantry, cold room, cabin, maintenance closet). |

### Data assets to create

| Class | |
|---|---|
| `UCrewRoster` | The crewmates that can be lost on the ship, and how many per run. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewRescueSubsystem` | Who was found and hired, and where this run placed them. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CrewRescue.DefaultName`, `CrewRescue.Prompt.Needs`, `CrewRescue.Prompt.Recruit`, `CrewRescue.Prompt.Talk`, `CrewRescue.Prompt.Waiting`

### Gameplay tags it defines

`Event.Crew.Arrived`, `Event.Crew.Distress`, `Event.Crew.Found`, `Event.Crew.Recruited`, `Event.Crew.Taken`, `Event.Intercom.Broadcast`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Loot.InjectItem`

### Console commands

`rescue.list`, `rescue.reset`

<!-- END GENERATED -->
