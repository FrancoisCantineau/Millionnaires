# NeedsSystem

Survival needs on the ship clock (UNeedComponent: stages, decay modifiers, save; UHungerComponent preset). Add them to a character in Blueprint. Depends only on the base plugins GameplayCore and SaveFramework: disable the plugin to remove needs from the game.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/NeedsSystem`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UHungerComponent` | Hunger: a UNeedComponent preset (Need.Hunger) with three stages, Hungry (50%), Famished (20%) and Starving (empty), plus the original satiety API so existing Blueprints keep working. |
| `UNeedComponent` | A survival gauge (hunger, fatigue, thirst, oxygen...): Max = fine, 0 = critical. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Need.Hunger`, `HUD.NeedStage.Famished`, `HUD.NeedStage.Hungry`, `HUD.NeedStage.Starving`

### Gameplay tags it defines

`Event.Need.StageChanged`, `Need.Hunger`, `Need.Hunger.Famished`, `Need.Hunger.Hungry`, `Need.Hunger.Starving`

<!-- END GENERATED -->
