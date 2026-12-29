# WeaponSystem

Reusable data-driven weapons: weapon actor with its own GAS attributes, attack modes (instant, burst, charging, beam), executors (line trace, projectile, hit box), resources (ammo, heat), durability, buffs, projectiles and a weapons manager component for characters.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`  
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
| `UWeaponTriggerComponent` | The player's hands on the weapons of the Weapons Manager next to it: forwarded inputs (IInputReceiverInterface) become attack, reload / clear a jam, next weapon, holster, drop. |
| `UWeaponViewMotionComponent` | Moves a held weapon by code, for a game without weapon animations: it comes up when drawn, kicks when it shoots, swings when it strikes, draws back while charging, goes down to reload and shakes when jammed. |
| `UWeaponsManagerComponent` | Equips weapons on the owning character: spawns them, attaches them to the mesh socket named in the weapon data, swaps the anim instance and the movement settings, and restores the character's own settings when unequip... |

### Actors to place or subclass

| Class | |
|---|---|
| `ADataWeapon` | A weapon made of its data asset alone: no Blueprint, no fire ability, no animation needed. |
| `ADelayedTriggerProjectile` | Projectile that processes its hit a delay after impact (DelayTimer), like a timed grenade. |
| `AProjectileBase` | Base projectile: collision, movement, trail, lifetime, and the damage given by the weapon when fired (FDamageData). |
| `AWeaponBase` | A weapon actor: data asset, attack mode, executor and resource (ammo or heat) as components, with optional durability and buffs. |
| `AWeaponPickup` | One precise weapon lying somewhere: its wear, rounds and quirks are kept. |

### Data assets to create

| Class | |
|---|---|
| `UProjectileData` | Data of a projectile: type, penetration, impact and trail effects, impact sound and decal. |
| `UWeaponData` | Data of a weapon: name, type, icon, damage, range, rate, ammo, reload, mesh, socket, sounds, montage, anim instance, AI noise, movement while held and executor. |
| `UWeaponQuirk` | What makes one found weapon different from the next: a bent sight, a sawn-off barrel, a silencer made of felt. |

### Interfaces to implement

| Class | |
|---|---|
| `IWeaponAmmoSourceInterface` | Where a weapon takes its spare ammo from, when it is not kept in the weapon itself. |

### Widgets

| Class | |
|---|---|
| `UAmmoWidgetBase` | Base HUD widget of the equipped weapon's ammo or heat. |
| `UWeaponStatusWidget` | One short line at the bottom of the screen ("Jammed! |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Weapon.Condition.Broken`, `Weapon.Condition.Damaged`, `Weapon.Condition.Good`, `Weapon.Condition.Worn`, `Weapon.NameWithQuirks`, `Weapon.Pickup`, `Weapon.Status.Broken`, `Weapon.Status.Condition`, `Weapon.Status.Empty`, `Weapon.Status.Jammed`, `Weapon.Status.NoAmmo`, `Weapon.Status.Rounds`, `Weapon.Status.RoundsSpare`, `Weapon.Unknown`

### Gameplay tags it defines

`Action.Weapon.Attack`, `Action.Weapon.Drop`, `Action.Weapon.Holster`, `Action.Weapon.Next`, `Action.Weapon.Reload`, `Damage.Kind.Blade`, `Damage.Kind.Blunt`, `Damage.Kind.Explosive`, `Damage.Kind.Fire`, `Damage.Kind.Pierce`, `Data.Weapon.AttackRange`, `Data.Weapon.AttackRate`, `Data.Weapon.CurrentAmmo`, `Data.Weapon.Damage`, `Data.Weapon.MaxAmmo`, `Data.Weapon.ProjectilesCount`, `Event.Weapon.Attack.End`, `Event.Weapon.Broken`, `Event.Weapon.Dropped`, `Event.Weapon.Empty`, `Event.Weapon.Fired`, `Event.Weapon.Hit`, `Event.Weapon.JamCleared`, `Event.Weapon.Jammed`, `Event.Weapon.Reload`, `Event.Weapon.Repaired`, `Event.Weapon.Taken`, `Event.Weapon.Worn`, `Weapon.Fire`, `Weapon.Type.Melee`, `Weapon.Type.Ranged`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.BodyRestored`, `Event.Crew.MemberDown`, `Event.Loot.Taken`, `Event.Player.KnockedOut`, `Event.Remote.Linked`

### Console commands

`weapons.give`, `weapons.list`, `weapons.patch`, `weapons.wear`

<!-- END GENERATED -->
