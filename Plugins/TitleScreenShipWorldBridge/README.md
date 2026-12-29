# TitleScreenShipWorldBridge

Continue and New game on the title screen use the save slot of the game. Nothing is saved while the title screen is up.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TitleScreenShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/SaveFramework`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/TitleScreen`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTitleScreenShipWorldBridge` | The title screen on the game's save slot (UMillionnaireSaveManager). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`TitleScreen.SavedAt`

<!-- END GENERATED -->
