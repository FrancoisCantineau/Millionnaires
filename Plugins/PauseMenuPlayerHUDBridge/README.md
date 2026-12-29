# PauseMenuPlayerHUDBridge

HUD options in the pause menu (shown, size, opacity, background). The keys that bring the whole HUD up join the list of keys to change.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuPlayerHUDBridge`, `Plugins/PlayerHUD`, `Plugins/GameplayCore`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuPlayerHUDBridge` | The HUD in the options; the keys that show all of it, in the list of keys. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.HUD`, `PauseMenu.HUD.Background`, `PauseMenu.HUD.Heading`, `PauseMenu.HUD.Help`, `PauseMenu.HUD.Marks`, `PauseMenu.HUD.Marks.Help`, `PauseMenu.HUD.Opacity`, `PauseMenu.HUD.Scale`, `PauseMenu.Key.HUDCheck`, `PauseMenu.Page.Interface`

<!-- END GENERATED -->
