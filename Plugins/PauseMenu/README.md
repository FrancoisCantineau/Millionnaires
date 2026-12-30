# PauseMenu

Escape (or Start): the game pauses and the menu opens. Resume, Save, Load, Options, Quit; mouse, keyboard or gamepad.
All in C++, nothing to place and no Blueprint to edit.

- `UPauseMenuSubsystem`: the menu. Knows no save system: bind `OnDescribeSave`, `OnSave`, `OnLoad`. `OpenOptions` shows the options alone (title screen).
- `UPauseMenuOptions`: the options, kept in GameUserSettings.ini and applied without the menu too.
- An option of your own: bind `OnGatherOptions` and add rows (`AddToggle`, `AddSlider`, `AddChoice`...) to a page, existing or new.
- A key read outside a mapping context: `UPauseMenuKeys::AddExternalKey`.

To set in Project Settings > Pause Menu: the look actions, the mapping contexts whose keys can change, the sound classes of each volume, the languages.

In the editor, Escape ends the Play session: use F10. Changes made to the assets in memory (keys, look modifiers) are undone when the game ends.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/PauseMenu`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuOptions` | The player's options: keeps them (GameUserSettings.ini), applies them to the game, and offers them as rows to the pause menu. |
| `UPauseMenuSubsystem` | The pause menu: Resume, Save, Load, Options, Quit. |

### Widgets

| Class | |
|---|---|
| `UPauseMenuWidget` | Draws the pages of the pause menu and handles the mouse, the keyboard and the gamepad itself: the rows are plain texts, so all three move the same selection. |

### Project Settings pages

| Class | |
|---|---|
| `UPauseMenuSettings` | Project Settings > Game > Pause Menu: what the game decides. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.ApplyVideo`, `PauseMenu.Back`, `PauseMenu.Brightness`, `PauseMenu.Brightness.Help`, `PauseMenu.Cancel`, `PauseMenu.Custom`, `PauseMenu.FieldOfView`, `PauseMenu.FieldOfView.Help`, `PauseMenu.FrameLimit`, `PauseMenu.FrameLimit.None`, `PauseMenu.Hint`, `PauseMenu.Hint.Listening`, `PauseMenu.Hint.Pad`, `PauseMenu.Hint.Pad.Listening`, `PauseMenu.InvertMouse`, `PauseMenu.InvertStick`, `PauseMenu.KeepVideo`, `PauseMenu.KeepVideo.Countdown`, `PauseMenu.KeepVideo.Keep`, `PauseMenu.KeepVideo.Revert`, `PauseMenu.Key.Reserved`, `PauseMenu.Key.Swapped`, `PauseMenu.Keys.Gamepad`, `PauseMenu.Keys.Help`, `PauseMenu.Keys.Keyboard`, `PauseMenu.Language`, `PauseMenu.Language.Help`, `PauseMenu.Load`, `PauseMenu.Load.Confirm`, `PauseMenu.Load.Failed`, `PauseMenu.Load.Warning`, `PauseMenu.MouseSensitivity`, `PauseMenu.Off`, `PauseMenu.On`, `PauseMenu.Options`, `PauseMenu.Page.Controls`, `PauseMenu.Page.Display`, `PauseMenu.Page.Keys`, `PauseMenu.Page.Language`, `PauseMenu.Page.Quality`, `PauseMenu.Page.Sound`, `PauseMenu.PressKey`, `PauseMenu.Quality.Cinematic`, `PauseMenu.Quality.Details`, `PauseMenu.Quality.Distance`, `PauseMenu.Quality.Edges`, `PauseMenu.Quality.Effects`, `PauseMenu.Quality.Epic`, `PauseMenu.Quality.High`, `PauseMenu.Quality.Light`, `PauseMenu.Quality.Low`, `PauseMenu.Quality.Medium`, `PauseMenu.Quality.Overall`, `PauseMenu.Quality.Overall.Help`, `PauseMenu.Quality.Post`, `PauseMenu.Quality.Reflections`, `PauseMenu.Quality.Shadows`, `PauseMenu.Quality.Textures`, `PauseMenu.Quit`, `PauseMenu.Quit.NoSave`, `PauseMenu.Quit.Save`, `PauseMenu.RenderScale`, `PauseMenu.RenderScale.Auto`, `PauseMenu.RenderScale.Help`, `PauseMenu.Reset`, `PauseMenu.Resolution`, `PauseMenu.Resume`, `PauseMenu.Save`, `PauseMenu.Save.Done`, `PauseMenu.Save.Failed`, `PauseMenu.Save.NotNow`, `PauseMenu.StickSensitivity`, `PauseMenu.Title`, `PauseMenu.VSync`, `PauseMenu.VSync.Help`, `PauseMenu.Video.Editor`, `PauseMenu.Volume.Master`, `PauseMenu.WindowMode`, `PauseMenu.WindowMode.Borderless`, `PauseMenu.WindowMode.Fullscreen`, `PauseMenu.WindowMode.Windowed`

### Console commands

`menu.close`, `menu.open`, `menu.options`, `menu.reset`, `menu.status`

<!-- END GENERATED -->
