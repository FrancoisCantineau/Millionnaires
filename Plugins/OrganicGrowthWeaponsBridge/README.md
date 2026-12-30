# OrganicGrowthWeaponsBridge

Weapons hurt the growth. Every `Event.Weapon.Hit` (WeaponSystem) on growth applies the weapon's base damage with a growth damage kind: weapon `DamageKinds` (Damage.Kind.Blade = cut, Fire = burn, Blunt = blunt, Pierce = pierce, Explosive = burn), or cut for a melee weapon without kinds and pierce for a ranged one. Obstructions take cuts well and bullets badly; hearts want fire. Cutting growth wears a blade faster (`WearPerCut` on its durability).

Disable it and weapons pass through the growth harmlessly; the hand torch still burns it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthWeaponsBridge`, `Plugins/GameplayCore`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/CombatCore`, `Plugins/OrganicGrowth`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthWeaponsBridge` | PROJECT GLUE between OrganicGrowth and WeaponSystem: every Event.Weapon.Hit whose target is growth (an obstruction, a heart, a breach's rim) hurts it with the kind matching the weapon (KindMapping), and a weapon that... |

### Project Settings pages

| Class | |
|---|---|
| `UOrganicGrowthWeaponsSettings` | Project Settings > Game > Organic Growth: Weapons. |

<!-- END GENERATED -->
