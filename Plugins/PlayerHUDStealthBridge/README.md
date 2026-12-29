# PlayerHUDStealthBridge

Bridge: exposure and noise gauges while the player hides or crouches, breath held, things to throw. PlayerHUD + Stealth.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDStealthBridge`, `Plugins/GameplayCore`, `Plugins/Stealth`, `Plugins/SaveFramework`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Stealth.Breath`, `HUD.Stealth.Exposure`, `HUD.Stealth.Exposure.Hidden`, `HUD.Stealth.Hidden`, `HUD.Stealth.Noise`

<!-- END GENERATED -->
