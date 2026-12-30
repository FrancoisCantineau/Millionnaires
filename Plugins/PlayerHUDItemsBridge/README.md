# PlayerHUDItemsBridge

A line on the HUD when something picked up does not fit in the bag.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDItemsBridge`, `Plugins/GameplayCore`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Item.NoRoom`

### Gameplay tags it defines

`Event.Item.NoRoom`

<!-- END GENERATED -->
