# Intercom

Two-way intercom: stations placed around the level, calls that ring at the consoles, physical buttons to answer, ask questions and hang up, calls that ring again then are missed. Callers answer from a data asset (caller profile). An impostor caller (a creature imitating a voice) can only replay lines it has heard: off-topic answers, a place that does not match the calling station, and no breath nor room tone on the line. Impostors are rationed. Heard voices are saved.

How to use it:
- Place `AIntercomStation` boxes in the rooms (give each a **Station Name**: the console shows it) and one with **Is Console** in the hub. Add `UIntercomButtonComponent` buttons to the console Blueprint: one *Answer or Hang Up*, one *Ask* per question.
- Create `UIntercomCallerProfile` assets (found automatically by `CallerId`): opening line, answers per question (`Intercom.Question.*`), fallback.
- Place calls with `UIntercomSubsystem::PlaceCall` (a bridge, a script, Blueprint), or let a creature do it (CreatureIntercomBridge).
- Question button labels are game texts too: `Intercom.Question.<last word of the tag>` (`Intercom.Question.Where`, `.Who`, `.Personal`).
- Console: `intercom.list`, `intercom.call <CallerId> [fake]`, `intercom.answer [Where|Who|Personal|hangup]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Intercom`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UIntercomButtonComponent` | A physical button of an intercom console: the player looks at it and uses it. |

### Actors to place or subclass

| Class | |
|---|---|
| `AIntercomStation` | An intercom box on a wall. |

### Data assets to create

| Class | |
|---|---|
| `UIntercomCallerProfile` | How someone answers on the intercom. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UIntercomSubsystem` | The intercom network: stations, calls, questions and the voices heard. |

### Project Settings pages

| Class | |
|---|---|
| `UIntercomSettings` | Project Settings > Game > Intercom. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Intercom.Answer.Fallback`, `Intercom.Answer.Where`, `Intercom.Button.Answer`, `Intercom.Button.Ask`, `Intercom.Button.HangUp`, `Intercom.Button.Silent`, `Intercom.Display.Connected`, `Intercom.Display.More`, `Intercom.Display.Ringing`, `Intercom.UnknownStation`

### Gameplay tags it defines

`Event.Intercom.Call.Answered`, `Event.Intercom.Call.Ended`, `Event.Intercom.Call.Incoming`, `Event.Intercom.Call.Missed`, `Event.Intercom.Call.Question`, `Intercom.Question.Personal`, `Intercom.Question.Where`, `Intercom.Question.Who`

### Console commands

`intercom.answer`, `intercom.call`, `intercom.list`

<!-- END GENERATED -->
