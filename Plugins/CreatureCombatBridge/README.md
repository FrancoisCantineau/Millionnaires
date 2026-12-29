# CreatureCombatBridge

Bridge: creatures react to weapons. Each kind resists some damage and fears other, staggers, flees when badly hurt, turns to whoever hit it, and stops for good when it dies. CreatureAI + CombatCore.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureCombatBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/CreatureAI`, `Plugins/LightSense`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureCombatBridge` | Creatures react to weapons: resistances and weaknesses, stagger, flight, they turn to whoever hit them, and their brain stops when they die (Event.Threat.Killed on the event bus). |

### Project Settings pages

| Class | |
|---|---|
| `UCreatureCombatSettings` | Project Settings > Game > Creatures and Weapons. |

### Gameplay tags it defines

`Damage.Kind.Blade`, `Damage.Kind.Blunt`, `Damage.Kind.Explosive`, `Damage.Kind.Fire`, `Damage.Kind.Pierce`

<!-- END GENERATED -->
