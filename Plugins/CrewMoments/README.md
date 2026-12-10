# CrewMoments

Moments with your companions in a hub, to keep their spirits up: share a meal (costs supplies), put on a record found out there (each one has its fans), give back a keepsake to its owner, let someone sleep. Each moment lowers stress and plays a short scene where the crew talks: confidences, clues, codes (Event.Knowledge.Learned), unlocked by who is there and what is already known. Scenes, records and keepsakes are data. The crew itself (who is aboard, stress, stores, sleep) comes from a provider (a bridge to your crew system). Saved.

How to use it:
- Implement `ICrewMomentsCrew` on any object (usually a bridge to your crew system, e.g. DispatchCrewMoments) and register it with `UCrewMomentsSubsystem::SetCrewProvider`.
- Place `ACrewMomentSpot` actors (a mesh each) and pick their **Activity**: *Shared meal*, *Music*, *Give back a keepsake*, *Let someone sleep*.
- Write scenes in `UCrewConversationSet` assets (found automatically). A scene plays when its context matches, its required members take part and its knowledge conditions hold; `Teaches` publishes `Event.Knowledge.Learned`.
- Records and keepsakes are inventory items with the *Crew Moments: Record* / *Crew Moments: Keepsake* fragment.
- Console: `moments.list`, `moments.reset [all]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CrewMoments`, `Plugins/SaveFramework`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ACrewMomentSpot` | A place in the hub where the player spends a moment with the crew: the mess table, the record player, the crew lockers, a bunk. |

### Data assets to create

| Class | |
|---|---|
| `UCrewConversationSet` | Scenes the crew can play during moments. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewMomentsSubsystem` | Shared state of the crew moments: the crew provider, scenes seen, what is known, cooldowns (on the game clock when GameplayCore's clock runs, else on real time), the record collection. |

### Interfaces to implement

| Class | |
|---|---|
| `ICrewMomentsCrew` | The crew, as a crew system knows it. |

### Project Settings pages

| Class | |
|---|---|
| `UCrewMomentsSettings` | Project Settings > Game > Crew Moments. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CrewMoments.Cooldown`, `CrewMoments.Keepsake.Absent`, `CrewMoments.Keepsake.Give`, `CrewMoments.Keepsake.None`, `CrewMoments.Meal.NoFood`, `CrewMoments.Meal.Prompt`, `CrewMoments.Music.Add`, `CrewMoments.Music.None`, `CrewMoments.Music.Play`, `CrewMoments.NoCrew`, `CrewMoments.Rest.Asleep`, `CrewMoments.Rest.Prompt`

### Gameplay tags it defines

`Event.Morale.Moment`, `Moment.Keepsake`, `Moment.Meal`, `Moment.Music`, `Moment.Rest`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Knowledge.Learned`

### Console commands

`moments.list`, `moments.reset`

<!-- END GENERATED -->
