# CreatureSaveBridge

Saves the creatures placed in the levels: a dead one stays dead, a wounded one keeps its wounds, each is where it was. Creatures brought by a nest, a director or an event are not concerned.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureSaveBridge`, `Plugins/SaveFramework`, `Plugins/CombatCore`, `Plugins/CreatureAI`, `Plugins/GameplayCore`, `Plugins/LightSense`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureSaveSubsystem` | Saves the pawns placed in the levels with a Creature component (record "Creatures"): dead ones are gone, the others are where they were with the health they had left. |

<!-- END GENERATED -->
