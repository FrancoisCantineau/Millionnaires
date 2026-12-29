# PlayerHUDWeaponsBridge

Bridge: the weapon in hand: name and quirks, rounds or heat, wear, jam, reload. It turns off the status line of the Weapon Trigger component, which says the same. PlayerHUD + WeaponSystem.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDWeaponsBridge`, `Plugins/GameplayCore`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/CombatCore`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Weapon.Broken`, `HUD.Weapon.Clearing`, `HUD.Weapon.Damaged`, `HUD.Weapon.Empty`, `HUD.Weapon.Heat`, `HUD.Weapon.Jammed`, `HUD.Weapon.NoAmmo`, `HUD.Weapon.Reloading`, `HUD.Weapon.Worn`

<!-- END GENERATED -->
