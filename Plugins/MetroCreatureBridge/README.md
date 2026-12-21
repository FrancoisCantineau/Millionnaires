# MetroCreatureBridge

The tunnels are creature territory. A train stopped dead between two stations (breakdown, power cut)
inside an `ACreatureTerritoryVolume` (600 cm margin) wakes that territory's creatures
(`Creature.State.Awakened`), makes the lights around it sputter once (`Event.Threat.Disturb`) and raises
the director's aggression (+0.15 per train, max 0.3) until it leaves. The emergency brake's screech and a
repair's banging are reported as AI noises by Metro itself.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MetroCreatureBridge`, `Plugins/Metro`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/LightSense`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMetroCreatureBridge` | PROJECT GLUE between Metro and CreatureAI: the tunnels are creature territory. |

<!-- END GENERATED -->
