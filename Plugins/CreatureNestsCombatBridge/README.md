# CreatureNestsCombatBridge

Weapons -> nests: listens to `UDamageStatic::OnDamageApplied` (CombatCore). Impacts on a nest actor are
`Nest.Damage.Impact`, radial damage hurts every nest in its radius as `Nest.Damage.Explosion`, with the
weapon's damage (SetByCaller `Data.Weapon.Damage`). Tuning in `DefaultGame.ini`, section
`[/Script/CreatureNestsCombatBridge.CreatureNestsCombatBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/CreatureNests`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsCombatBridge` | Weapons -> nests. |

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Weapon.Hit`

<!-- END GENERATED -->
