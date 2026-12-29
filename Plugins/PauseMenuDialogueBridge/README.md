# PauseMenuDialogueBridge

Subtitle options in the pause menu: shown, size, background. An example of the real subtitle stays on screen while the page is open.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuDialogueBridge` | The subtitles in the options, and an example of them while the page is open. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.Page.Interface`, `PauseMenu.Subtitles`, `PauseMenu.Subtitles.Background`, `PauseMenu.Subtitles.Example`, `PauseMenu.Subtitles.ExampleSpeaker`, `PauseMenu.Subtitles.Heading`, `PauseMenu.Subtitles.Size`

<!-- END GENERATED -->
