# GamepadSupport

A gamepad for a game made with a keyboard, without touching its assets. Buttons for the actions of the game are listed in the
settings and put, while the game runs, in contexts made in memory beside the game's own. One held button gives the others a
second use. The plugin also knows which device the player holds, names and draws the buttons (Xbox or PlayStation), turns the
view at a steady speed, makes the pad vibrate on events of the bus, and moves a pointer with the left stick on screens made
for the mouse.

Other plugins never see this one: they ask `PlayerDevice` in GameplayCore. Disable it and they show keyboard keys again.

Console: `pad.status`, `pad.style xbox|ps`, `pad.vibrate [strength]`, `pad.use 0|1`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/GamepadSupport`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UGamepadSubsystem` | The gamepad, for the whole game: gives buttons to the actions of the settings, knows which device the player holds (PlayerDevice), names and draws the buttons, makes the pad vibrate, and moves a pointer with the left... |

### Project Settings pages

| Class | |
|---|---|
| `UGamepadSettings` | What the game gives to the gamepad. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Gamepad.Key.DPadDown`, `Gamepad.Key.DPadLeft`, `Gamepad.Key.DPadRight`, `Gamepad.Key.DPadUp`, `Gamepad.Key.LeftStick`, `Gamepad.Key.RightStick`

### Console commands

`pad.status`, `pad.style`, `pad.use`, `pad.vibrate`

<!-- END GENERATED -->
