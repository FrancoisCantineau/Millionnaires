# PlayerHUDConsumablesBridge

A line at the top of the screen when the key to heal, to eat or to change the battery does nothing: no such item in the
bag, or no need for it. When it works, the gauges say so.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDConsumablesBridge`, `Plugins/GameplayCore`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.QuickUse.NoBattery`, `HUD.QuickUse.NoFood`, `HUD.QuickUse.NoHealth`, `HUD.QuickUse.NotNeeded`

### Gameplay tags it defines

`Event.Consumable.Refused`, `Event.Consumable.Used`

<!-- END GENERATED -->
