# PauseMenuAccessibilityBridge

The Accessibility page, first of the options: colour correction, flashes, camera shake, sounds written on screen (with an example), and one line per
action that can be started with one press instead of holding its key. A link leads to the subtitles.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuAccessibilityBridge`, `Plugins/Accessibility`, `Plugins/GameplayCore`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuAccessibilityBridge` | The Accessibility page, first of the options, with an example of the sounds written on screen. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.Access.Colors`, `PauseMenu.Access.Colors.Blue`, `PauseMenu.Access.Colors.Green`, `PauseMenu.Access.Colors.Help`, `PauseMenu.Access.Colors.Normal`, `PauseMenu.Access.Colors.Red`, `PauseMenu.Access.Colors.Strength`, `PauseMenu.Access.Cues`, `PauseMenu.Access.Cues.All`, `PauseMenu.Access.Cues.Help`, `PauseMenu.Access.Cues.Important`, `PauseMenu.Access.Cues.Off`, `PauseMenu.Access.Cues.Size`, `PauseMenu.Access.Flashes`, `PauseMenu.Access.Flashes.Help`, `PauseMenu.Access.Hearing`, `PauseMenu.Access.Hold`, `PauseMenu.Access.Hold.Help`, `PauseMenu.Access.Hold.Hold`, `PauseMenu.Access.Hold.Once`, `PauseMenu.Access.Movement`, `PauseMenu.Access.Shake`, `PauseMenu.Access.Shake.Help`, `PauseMenu.Access.Subtitles`, `PauseMenu.Access.Vision`, `PauseMenu.Page.Accessibility`

<!-- END GENERATED -->
