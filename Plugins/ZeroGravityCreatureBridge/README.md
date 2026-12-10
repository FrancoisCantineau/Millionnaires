# ZeroGravityCreatureBridge

Creatures know when they are weightless: brain state tags `Creature.State.Weightless` (in a weightless area, floating or clinging) and `Creature.State.Adrift` (floating helplessly), to require or block behaviours in archetypes. Adds the **Zero-G Lunge** behaviour: a creature that clings to the walls winds up, then flies straight at the player. Disable it and creatures float or cling without changing their mind.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ZeroGravityCreatureBridge`, `Plugins/GameplayCore`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/LightSense`, `Plugins/EnemyAI`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZeroGravityCreatureBridge` | PROJECT GLUE between ZeroGravity and CreatureAI. |

### Gameplay tags it defines

`Creature.State.Adrift`, `Creature.State.Weightless`

<!-- END GENERATED -->
