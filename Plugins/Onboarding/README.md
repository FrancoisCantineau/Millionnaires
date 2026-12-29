# Onboarding

Teach the game without help screens. A lesson is data: when it is the right moment to teach it, what proves the player understood, and a ladder of hints that only climbs while the player does not get it (a voice line, a lamp blinking on the right console, a discreet line of text last). A player who does it alone never hears the lesson. A scenario chains beats for the opening hour of a game. Saved; the amount of help is a player setting.

How to use it:
- Add `UOnboardingPlayerComponent` to the player pawn (Blueprint). It watches the inputs the pawn forwards to its components (`IInputReceiverInterface`) and shows the hint widget.
- Write `UOnboardingLesson` assets (found automatically). Each has a `LessonTag` (`Onboarding.Lesson.*`, in your tag table) and triggers: **Opportunities** (the moment), **Proofs** (it is understood), **Struggles** (next hint now), **Close When** (the moment passed). A trigger is a bus event (with tag / name filters), an input tag, or a polled condition held N seconds.
- Wrong moments: **Hold While** (conditions) keeps a lesson from opening by itself and keeps its hints quiet; **Opportunity Lasts Seconds** lets an event that came too early still count. Ready-made conditions: *Between Events* (away on a mission, a monster near: true from one event to another, saved), *Before Scenario Beat* (keep it for later in the opening), *Not*, *Lessons Learned*, *Player Near Anchor*, *Player Standing Still*.
- Hint steps: a delay, a line (routed by bridges to your speakers; else played in 2D), a screen text with `{Key}` (the key bound to the step's input action), anchors to make blink, actions.
- Put `UOnboardingAnchorComponent` on what hints point at (a console): its components tagged `OnboardingHighlight` blink while highlighted. Put `AOnboardingVolume` boxes where a place is the moment (`Event.Onboarding.Area.Entered / Left`).
- A `UOnboardingScenario` lists beats: start actions, lessons to open and wait for, extra completion triggers, min / max duration, end actions. Set the first play scenario in Project Settings > Game > Onboarding. Level scripts hook on `Event.Onboarding.Beat.Started` / `Event.Onboarding.Cue` (Name). Actions marked *Run When Skipped* still run when the player skips the scenario. After a load, or in another body, the beat goes on where it was: only actions marked *Run When Resumed* run again.
- Lessons whose proofs cannot fire in this build (a plugin disabled) are skipped by themselves; a beat also stops waiting after its *Max Seconds*. Nothing can block the game.
- Hint mode (player setting, saved in the user settings): *Full*, *Diegetic* (no text on screen), *Off*. `UOnboardingSubsystem::SetHintMode`. `RepeatLessons` teaches everything again.
- A page of what the player knows: `GetGuideLessons` (lessons met so far that have a *Summary*, by *Guide Order*) and `GetGuideText`. Other `{Tokens}` in texts, for keys that are not input actions: `RegisterTextToken`.
- Drive it without depending on it: `Request.Onboarding.Open / Learn` (AdditionalTags = lessons), `Request.Onboarding.StartScenario` (Name), `Request.Onboarding.SkipScenario`.
- Console: `onboarding.list`, `onboarding.open <Lesson>`, `onboarding.learn <Lesson>`, `onboarding.start <Scenario>`, `onboarding.next`, `onboarding.skip`, `onboarding.reset`, `onboarding.mode full|diegetic|off`.
- Packaged builds: lessons and scenarios are not referenced by anything, so list their folder in Asset Manager > Primary Asset Types To Scan (types `OnboardingLesson`, `OnboardingScenario`).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Onboarding`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UOnboardingAnchorComponent` | Something a hint can point at without any arrow on screen: the console that rings, the locker, the map screen. |
| `UOnboardingPlayerComponent` | Add it to the player pawn (Blueprint). |

### Actors to place or subclass

| Class | |
|---|---|
| `AOnboardingVolume` | A box that tells the bus when the player walks in or out (Event.Onboarding.Area.Entered / Left, AdditionalTags = AreaTag). |

### Data assets to create

| Class | |
|---|---|
| `UOnboardingLesson` | One thing the player must understand (the flashlight, answering the intercom, light freezes the creature...). |
| `UOnboardingScenario` | The opening of a game, beat after beat (wake-up, the console, the first call, the first mission...). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOnboardingSubsystem` | Teaches the game: lessons (UOnboardingLesson, found automatically), their hint ladders, the scenario of the opening hour (UOnboardingScenario). |

### Widgets

| Class | |
|---|---|
| `UOnboardingHintWidget` | The discreet hint line. |

### Project Settings pages

| Class | |
|---|---|
| `UOnboardingSettings` | Project Settings > Game > Onboarding. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Onboarding.Key.Unbound`

### Gameplay tags it defines

`Event.Onboarding.Area.Entered`, `Event.Onboarding.Area.Left`, `Event.Onboarding.Beat.Completed`, `Event.Onboarding.Beat.Started`, `Event.Onboarding.Cue`, `Event.Onboarding.Lesson.Closed`, `Event.Onboarding.Lesson.Hint`, `Event.Onboarding.Lesson.Learned`, `Event.Onboarding.Lesson.Opened`, `Event.Onboarding.Scenario.Completed`, `Event.Onboarding.Scenario.Started`, `Onboarding.Anchor`, `Onboarding.Area`, `Onboarding.Lesson`, `Request.Onboarding.Learn`, `Request.Onboarding.Open`, `Request.Onboarding.SkipScenario`, `Request.Onboarding.StartScenario`

### Console commands

`onboarding.learn`, `onboarding.list`, `onboarding.mode`, `onboarding.next`, `onboarding.open`, `onboarding.reset`, `onboarding.skip`, `onboarding.start`

<!-- END GENERATED -->
