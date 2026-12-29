# PlayerHUDFlashlightBridge

Bridge: the battery of the flashlight (gauge `Flashlight`), only while the player has one. PlayerHUD + Flashlight.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDFlashlightBridge`, `Plugins/GameplayCore`, `Plugins/Flashlight`, `Plugins/SaveFramework`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Flashlight`, `HUD.Flashlight.Crank`, `HUD.Flashlight.Dimmed`, `HUD.Flashlight.Empty`, `HUD.Flashlight.Low`

<!-- END GENERATED -->
