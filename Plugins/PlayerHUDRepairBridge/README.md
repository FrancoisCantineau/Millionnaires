# PlayerHUDRepairBridge

Bridge: a bar for the repair in progress, another for a point that only holds for a moment. PlayerHUD + RepairPoints.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDRepairBridge`, `Plugins/GameplayCore`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Repair.Holding`, `HUD.Repair.Working`

<!-- END GENERATED -->
