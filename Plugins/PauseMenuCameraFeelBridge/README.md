# PauseMenuCameraFeelBridge

An option to stop the sway of the camera (steps, breath, wider view when sprinting) for players it makes sick.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuCameraFeelBridge`, `Plugins/CameraFeel`, `Plugins/GameplayCore`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuCameraFeelBridge` | Sway of the camera on or off, on every body the player takes. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.CameraMoves`, `PauseMenu.CameraMoves.Help`

<!-- END GENERATED -->
