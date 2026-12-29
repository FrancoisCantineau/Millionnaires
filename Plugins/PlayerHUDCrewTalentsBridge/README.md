# PlayerHUDCrewTalentsBridge

Says who you are now after a relay (job, what they are good at, what holds them back), and when a fear or an injury starts to weigh.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDCrewTalentsBridge`, `Plugins/GameplayCore`, `Plugins/CrewTalents`, `Plugins/SaveFramework`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.CrewTalents.Who`

<!-- END GENERATED -->
