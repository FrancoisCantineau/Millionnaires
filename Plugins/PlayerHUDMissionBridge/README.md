# PlayerHUDMissionBridge

Bridge: the running mission: steps to do and done, way back, parts to bring. The time left is the word of the dashboard notes, never a countdown. PlayerHUD + ShipMission.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDMissionBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Mission.Count`, `HUD.Mission.Return`, `HUD.Mission.Worse`

<!-- END GENERATED -->
