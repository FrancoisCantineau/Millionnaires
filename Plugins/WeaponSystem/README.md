# WeaponSystem

Reusable data-driven weapons: weapon actor with its own GAS attributes, attack modes (instant, burst, charging, beam), executors (line trace, projectile, hit box), resources (ammo, heat), durability, buffs, projectiles and a weapons manager component for characters.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/WeaponSystem`, `Plugins/GameplayCore`, `Plugins/CombatCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UAmmoWeaponComponent` | Magazine + spare ammo, with a timed reload. |
| `UAttackModeComponentBase` | Base of a weapon's attack modes: when and how often the weapon fires, delegating the hit to an executor. |
| `UBeamAttackModeComponent` | Attack mode that fires a continuous beam while the trigger is held. |
| `UBurstAttackModeComponent` | Attack mode that fires a burst of shots per trigger press. |
| `UChargingAttackModeComponent` | Attack mode that charges while held and fires on release, stronger the longer it was charged. |
| `UDisapearEffectComponent` | Weapon hit effect that destroys the actor that was hit (debug / special weapons). |
| `UHeatWeaponComponent` | Weapon resource based on heat instead of ammo: each shot adds heat, cooling starts after a delay, and the weapon stops at the overheat threshold. |
| `UHitBoxExecutor` | Attack executor for melee: a hit box that damages each actor it overlaps once per attack. |
| `UInstantAttackModeComponent` | Attack mode that fires once per trigger press, or continuously in full auto. |
| `ULineTraceExecutor` | Attack executor for hitscan weapons: line traces from the muzzle, with spread. |
| `UProjectileExecutor` | Attack executor that spawns projectiles (UProjectileData). |
| `UWeaponBuffComponent` | Buffs and debuffs on a weapon's damage, fire rate, range and critical stats, as additive or multiplicative modifiers. |
| `UWeaponDurabilityComponent` | Durability of a weapon. |
| `UWeaponResourceComponentBase` | Base of what a weapon consumes to fire (ammo, heat): can it fire, consume, reload, and the text shown on the HUD. |
| `UWeaponsManagerComponent` | Equips weapons on the owning character: spawns them, attaches them to the mesh socket named in the weapon data, swaps the anim instance and the movement settings, and restores the character's own settings when unequip... |

### Actors to place or subclass

| Class | |
|---|---|
| `ADelayedTriggerProjectile` | Projectile that processes its hit a delay after impact (DelayTimer), like a timed grenade. |
| `AProjectileBase` | Base projectile: collision, movement, trail, lifetime, and the damage given by the weapon when fired (FDamageData). |
| `AWeaponBase` | A weapon actor: data asset, attack mode, executor and resource (ammo or heat) as components, with optional durability and buffs. |

### Data assets to create

| Class | |
|---|---|
| `UProjectileData` | Data of a projectile: type, penetration, impact and trail effects, impact sound and decal. |
| `UWeaponData` | Data of a weapon: name, type, icon, damage, range, rate, ammo, reload, mesh, socket, sounds, montage, anim instance, AI noise, movement while held and executor. |

### Interfaces to implement

| Class | |
|---|---|
| `IWeaponAmmoSourceInterface` | Where a weapon takes its spare ammo from, when it is not kept in the weapon itself. |

### Widgets

| Class | |
|---|---|
| `UAmmoWidgetBase` | Base HUD widget of the equipped weapon's ammo or heat. |

### Gameplay tags it defines

`Damage.Kind.Blade`, `Damage.Kind.Blunt`, `Damage.Kind.Explosive`, `Damage.Kind.Fire`, `Damage.Kind.Pierce`, `Data.Weapon.AttackRange`, `Data.Weapon.AttackRate`, `Data.Weapon.CurrentAmmo`, `Data.Weapon.Damage`, `Data.Weapon.MaxAmmo`, `Data.Weapon.ProjectilesCount`, `Event.Weapon.Attack.End`, `Event.Weapon.Hit`, `Weapon.Fire`, `Weapon.Type.Melee`, `Weapon.Type.Ranged`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Loot.Taken`

<!-- END GENERATED -->
