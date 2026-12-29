# CrewVoices

What the characters say, and when: a book of lines (data) and the events that make them talk. It finds the line, somebody
else makes it heard (`OnTalk`: here the radio, through CrewVoicesDialogueBridge).

A line is chosen among those that fit the moment: the situation, what it is about (tags), who it is about, who is there,
how stressed they are, who the player is. The most precise first, the never said first, never twice within
`Repeat Seconds`. When everything was said, nobody talks.

- **Book** (`UCrewVoiceBook`): characters, triggers (event of the bus, chance, delay, cooldown, priority), hushes (events
  that make everyone hold their breath), entries (one line or a short exchange).
- **Special speakers**: `Listener` (the one the player controls; the starting character stays silent), `Subject` (the one the
  event is about), none (anyone there).
- **Words**: `{Subject}`, `{Listener}`, and those given by the caller. A line whose word is unknown is never picked.
- **Another system wants a voice**: `React` (now, no chance or cooldown) or `FindLine` (one line, it shows it itself).
- **Who is there**: an object implementing `ICrewVoicesCast` (`SetCastProvider`). Without one, everybody, and calm.
- Recorded voices: the `Voice` of a line. Empty = subtitle only.
- What was said is saved (record `CrewVoices`).

Console: `voices.status`, `voices.say <Situation> [subject|-] [tag...]`, `voices.reset`.

In this game: `Docs/Voix/README.md`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CrewVoices`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UCrewVoiceBook` | The characters, what they react to, and everything they can say. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewVoicesSubsystem` | Finds what the crew says, and when. |

### Interfaces to implement

| Class | |
|---|---|
| `ICrewVoicesCast` | Who is there, as a crew system knows it. |

### Project Settings pages

| Class | |
|---|---|
| `UCrewVoicesSettings` | Project Settings > Game > Crew Voices. |

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Comms.Ended`, `Event.Comms.Started`

### Console commands

`voices.reset`, `voices.say`, `voices.status`

<!-- END GENERATED -->
