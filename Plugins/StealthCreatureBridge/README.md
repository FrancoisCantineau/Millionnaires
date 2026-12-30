# StealthCreatureBridge

Bridge: creatures and stealth. Exposure shortens the distance they feel and see the player from, walls and decks muffle what they hear, every creature that hears goes and looks at noises and searches hiding spots. Stealth + CreatureAI.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StealthCreatureBridge`, `Plugins/Stealth`, `Plugins/SaveFramework`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStealthCreatureBridge` | Stealth <-> creatures. |

### Project Settings pages

| Class | |
|---|---|
| `UStealthCreatureSettings` | Project Settings > Game > Stealth: Creatures. |

<!-- END GENERATED -->
