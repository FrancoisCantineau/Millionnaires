# PauseMenuGamepadBridge

The gamepad in the options: its buttons are listed and changed with the keys, and the Controls page gets the names of the
buttons (Xbox or PlayStation), the vibration and the one-press run and crouch.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuGamepadBridge`, `Plugins/GamepadSupport`, `Plugins/GameplayCore`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuGamepadBridge` | Offers the buttons of the gamepad on the page of the keys, and its choices on the Controls page. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.Gamepad`, `PauseMenu.Gamepad.PressOnce`, `PauseMenu.Gamepad.PressOnce.Help`, `PauseMenu.Gamepad.Style`, `PauseMenu.Gamepad.Style.PlayStation`, `PauseMenu.Gamepad.Style.Xbox`, `PauseMenu.Gamepad.Vibration`

<!-- END GENERATED -->
