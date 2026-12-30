# PlayerHUDCombatBridge

Bridge: the player's health on the HUD (gauge `Health`), darker screen edges on a hit, no HUD on a dead body. PlayerHUD + CombatCore.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Health`, `HUD.Health.Critical`, `HUD.Health.Wounded`

<!-- END GENERATED -->
