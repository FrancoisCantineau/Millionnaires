# PauseMenuShipWorldBridge

Save, Load and Save and quit in the pause menu, on the game's save slot. Without it the menu has neither.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PauseMenuShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/PauseMenu`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPauseMenuShipWorldBridge` | Save and Load of the pause menu, on the game's save slot (UMillionnaireSaveManager). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`PauseMenu.NeverSaved`, `PauseMenu.SavedAt`

<!-- END GENERATED -->
