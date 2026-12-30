# CombatCore

Reusable GAS combat foundation: health/damage attribute set, damage execution, damage helpers (impact + radial), health library, death handler with death behaviours, ability list struct and character GAS setup.

`UDamageStatic::OnDamageApplied` (native, static) is broadcast by both damage helpers, so things that
are not GAS actors (nests, destructible props) can react through a bridge.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CombatCore`  
**Engine plugins:** GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UDeathHandlerComponent` | Runs the death behaviours set on it (ragdoll, wake-up...) when its owner dies (State.Dead). |

### Interfaces to implement

| Class | |
|---|---|
| `IAbilityListOwner` | Implemented (in C++) by characters that own a priority-sorted list of GAS abilities, as filled by FCharacterGASSetup::GiveAbilities. |

### Blueprint function libraries

| Class | |
|---|---|
| `UDamageStatic` | Blueprint helpers to apply damage described by an FDamageData: on one actor at an impact point, or in a radius. |
| `UHealthLibrary` | Single entry point to read or change an actor's health. |

### Gameplay tags it defines

`Damage.Calculation`, `Data.Base.Health.Current`, `Data.Base.Health.Max`, `GameplayAbility.Death`, `GameplayAbility.HitReaction`, `State.Dead`, `State.Freeze.Frozen`, `State.Health.Low`

<!-- END GENERATED -->
