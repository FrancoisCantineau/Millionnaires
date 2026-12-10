# Sabotage

A hidden culprit among known suspects sabotages the world on a clock. Each act is prepared then committed at a placed site, and leaves a clue revealing one of the culprit's traits. The player deduces who it is (clues, alibis, testimonies that may be lies, documents), can catch the culprit in the act, and accuses at an evidence board. Saved, driven by data, talks through the event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Sabotage`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ASabotageBoard` | The evidence board of the control room: facts, alibis, testimonies, notes, suspects. |
| `ASabotageClue` | Evidence left by an act: a cut cable, a cigar stub, an officer's button. |
| `ASabotageSite` | A place the culprit can strike: a breaker box, a valve, a door control, a server rack. |
| `ASabotageSuspectCard` | A suspect's card pinned on the board: shows its name and status; interacting twice within a few seconds accuses it (the first press asks for confirmation). |

### Data assets to create

| Class | |
|---|---|
| `USabotageCase` | An investigation as data: the suspects, what clues look like, the acts and their pace. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USabotageSubsystem` | The investigation: who the culprit is, the acts on the game clock, what the player knows. |

### Project Settings pages

| Class | |
|---|---|
| `USabotageSettings` | Project Settings > Game > Sabotage. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Sabotage.Board.Alibi`, `Sabotage.Board.Fact`, `Sabotage.Board.FactsHeader`, `Sabotage.Board.Lost`, `Sabotage.Board.NoCase`, `Sabotage.Board.NotesHeader`, `Sabotage.Board.Nothing`, `Sabotage.Board.Solved`, `Sabotage.Board.SuspectsHeader`, `Sabotage.Board.TestimoniesHeader`, `Sabotage.Board.Testimony`, `Sabotage.Board.Title`, `Sabotage.DefaultClueName`, `Sabotage.Prompt.Accuse`, `Sabotage.Prompt.Board`, `Sabotage.Prompt.Confirm`, `Sabotage.Prompt.Examine`, `Sabotage.Status.Accused`, `Sabotage.Status.Cleared`, `Sabotage.Status.Culprit`, `Sabotage.Status.Suspect`

### Gameplay tags it defines

`Event.Sabotage.CaseStarted`, `Event.Sabotage.Committed`, `Event.Sabotage.Interrupted`, `Event.Sabotage.Preparing`, `Event.Sabotage.Revealed`, `Event.Sabotage.Solved`, `Event.Sabotage.Testimony`, `Event.Sabotage.WrongAccusation`, `Sabotage.Act`, `Sabotage.Act.Power`, `Sabotage.Hint`, `Sabotage.SuspectKind`, `Sabotage.SuspectKind.Machine`, `Sabotage.SuspectKind.Person`, `Sabotage.Trait`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Knowledge.Learned`

### Console commands

`sabotage.accuse`, `sabotage.act`, `sabotage.hint`, `sabotage.start`, `sabotage.status`, `sabotage.stop`

<!-- END GENERATED -->
