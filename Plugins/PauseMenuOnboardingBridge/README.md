# PauseMenuOnboardingBridge

Options of the tutorial, on the page Interface of the pause menu: how much help the player gets (`UOnboardingSubsystem::SetHintMode`), skip the opening, be told everything again. A change of help level applies at once and stays for the next games.

Each page shown is published on the bus (`Event.PauseMenu.PageShown`, Name = page id), so opening the menu can be the proof of a lesson. The key of the menu is available in hint texts as `{MenuKey}`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuOnboardingBridge`, `Plugins/GameplayCore`, `Plugins/Onboarding`, `Plugins/SaveFramework`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuOnboardingBridge` | The options of the tutorial, and the menu as a lesson. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.Guide`, `PauseMenu.Guide.Diegetic`, `PauseMenu.Guide.Full`, `PauseMenu.Guide.Mode`, `PauseMenu.Guide.Mode.Help`, `PauseMenu.Guide.Off`, `PauseMenu.Guide.Repeat`, `PauseMenu.Guide.Repeat.Help`, `PauseMenu.Guide.Skip`, `PauseMenu.Guide.Skip.Help`

### Gameplay tags it defines

`Event.PauseMenu.PageShown`

<!-- END GENERATED -->
