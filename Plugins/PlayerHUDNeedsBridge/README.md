# PlayerHUDNeedsBridge

Bridge: one gauge per Need component of the player (its id is the end of the need tag: `Hunger`), with the stage in words. PlayerHUD + NeedsSystem.

Wording: `HUD.Need.<Need>` and `HUD.NeedStage.<Stage>` in Game Texts (`HUD.Need.Hunger`, `HUD.NeedStage.Hungry`...); without them, the names set on the component.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDNeedsBridge`, `Plugins/GameplayCore`, `Plugins/NeedsSystem`, `Plugins/SaveFramework`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

<!-- END GENERATED -->
