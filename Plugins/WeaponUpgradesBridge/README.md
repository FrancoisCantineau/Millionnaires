# WeaponUpgradesBridge

Bridge: workbench upgrades change weapons (magazine, reload time, spare ammo, durability, wear, jams, spread), per weapon or for all of them, and the Repair Weapon recipe action repairs the most worn weapon you carry. Upgrades + WeaponSystem.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/WeaponUpgradesBridge`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/Upgrades`, `Plugins/SaveFramework`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Upgrades.Reason.NeedsOverhaul`, `Upgrades.Reason.NothingToRepair`, `Upgrades.Reason.NothingToStrip`

### Gameplay tags it defines

`Stat.Weapon.Durability`, `Stat.Weapon.JamChance`, `Stat.Weapon.JamClearTime`, `Stat.Weapon.Magazine`, `Stat.Weapon.ReloadTime`, `Stat.Weapon.Reserve`, `Stat.Weapon.Spread`, `Stat.Weapon.Wear`, `Upgrade.Action.OverhaulWeapon`, `Upgrade.Action.RepairWeapon`, `Upgrade.Action.StripWeapon`

<!-- END GENERATED -->
