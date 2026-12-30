# Endings

How a game can end, all of it data (`UEndingScriptAsset`, set in Project Settings > Game > Endings). Nothing begins before the player knows
enough, nothing ends unless they choose it, and after an epilogue the game goes on where it was.

- **Stages**: where the final decision stands. A stage offers choices, or waits a while on the game clock before the next one.
- **Choices**: from which places, what the player must know (and what to tell them as long as it is missing), the stage that follows, the
  epilogue it shows. Whoever shows them (a terminal, a door...) calls `UEndingSubsystem::GetOffers(Place)` and `Choose`.
- **Counters**: facts of this game counted on bus events. A choice made is a fact too.
- **Epilogues**: pages of text over a black screen, each one shown only if its conditions are true. `UEndingWidget` can be replaced.
- **Bus**: `Event.Ending.Stage`, `Event.Ending.Chosen`, `Event.Ending.Begins`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Endings`, `Plugins/GameplayCore`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UEndingScriptAsset` | How the game can end, as data. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UEndingScreenSubsystem` | Puts the epilogue on screen, over the paused game, and gives the game back afterwards. |
| `UEndingSubsystem` | Where the game stands with its end (global save record "Endings"). |

### Widgets

| Class | |
|---|---|
| `UEndingWidget` | The epilogue: one paragraph at a time on black, then the title and what to do next. |

### Project Settings pages

| Class | |
|---|---|
| `UEndingsSettings` | Project Settings > Game > Endings. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Ending.GoOn`, `Ending.NewGame`, `Ending.NewGame.Confirm`, `Ending.NewGame.Error`, `Ending.NewGame.Warning`, `Ending.Next`, `Ending.Next.Pad`

### Gameplay tags it defines

`Event.Ending`, `Event.Ending.Begins`, `Event.Ending.Chosen`, `Event.Ending.Stage`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Knowledge.Learned`

### Console commands

`ending.arrive`, `ending.choose`, `ending.learn`, `ending.reset`, `ending.show`, `ending.status`

<!-- END GENERATED -->
