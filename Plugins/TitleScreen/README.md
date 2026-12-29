# TitleScreen

The screen the game opens on: continue, new game, quit. Shown over the first level, held paused behind it. Knows no save system: a bridge or a Blueprint answers it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/TitleScreen`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTitleScreenSubsystem` | Continue / New game / Quit, over the first level of the game, which waits paused behind. |

### Widgets

| Class | |
|---|---|
| `UTitleScreenWidget` | The title screen. |

### Project Settings pages

| Class | |
|---|---|
| `UTitleScreenSettings` | Project Settings > Game > Title Screen. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`TitleScreen.Continue`, `TitleScreen.Error`, `TitleScreen.NewGame`, `TitleScreen.NewGame.Confirm`, `TitleScreen.NewGame.Warning`, `TitleScreen.Quit`, `TitleScreen.Title`

### Console commands

`title.close`, `title.show`

<!-- END GENERATED -->
