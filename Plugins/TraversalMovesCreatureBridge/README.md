# TraversalMovesCreatureBridge

Creatures know when their prey's hands are busy: brain state tags `Creature.State.PreyClimbing` (the target mantles, vaults, hangs from a ledge or is on a ladder) and `Creature.State.PreyProne` (it lies down), updated every 0.25 s, to require or block behaviours in archetypes. Adds the **Ambush Climber** behaviour: the creature runs to where the climb ends and waits there, facing the player. Hearing needs nothing here (Traversal Moves reports its own noises). Disable it and creatures ignore how the player moves.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TraversalMovesCreatureBridge`, `Plugins/GameplayCore`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/LightSense`, `Plugins/EnemyAI`, `Plugins/TraversalMoves`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesCreatureBridge` | PROJECT GLUE between TraversalMoves and CreatureAI. |

### Gameplay tags it defines

`Creature.State.PreyClimbing`, `Creature.State.PreyProne`

<!-- END GENERATED -->
