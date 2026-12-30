# CreatureNestsCreatureBridge

Nests <-> CreatureAI: nest creatures get the territory around their nest, creatures nearby rush to a
nest under attack (a loud noise), nests of the player's territories raise the director's aggression
(key `CreatureNests`). Tuning in `DefaultGame.ini`, section
`[/Script/CreatureNestsCreatureBridge.CreatureNestsCreatureBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsCreatureBridge`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/GameplayCore`, `Plugins/LightSense`, `Plugins/EnemyAI`, `Plugins/CreatureNests`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsCreatureBridge` | Nests <-> creatures: - a creature coming out of a nest lives in the Creature Territory Volume around its nest (when its Creature component has no territory yet), so it roams and ambushes near it; - when a nest is hurt... |

<!-- END GENERATED -->
