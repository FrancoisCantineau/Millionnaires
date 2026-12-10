# RemoteOperationCreatureBridge

Creatures (pawns with a `UCreatureComponent`) within `ContactRadius` of a machine being driven damage it (`DamagePerSecond`), so crawling into a lair with the drone can end with a dead feed. Values in `DefaultGame.ini`, section `[/Script/RemoteOperationCreatureBridge.RemoteOperationCreatureBridge]` (`bHitIdleMachines` also hits machines left behind).

The rest needs no glue: lure noises reach AI hearing, a machine's lamp is a light LightSense measures (the light-shy creature reacts to it), and creatures keep hunting the operator's body since the player never leaves it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RemoteOperationCreatureBridge`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/GameplayCore`, `Plugins/LightSense`, `Plugins/EnemyAI`, `Plugins/RemoteOperation`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`  
**Engine plugins:** CableComponent, EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URemoteOperationCreatureBridge` | PROJECT GLUE between RemoteOperation and CreatureAI: a creature within ContactRadius of a machine being driven damages it (DamagePerSecond), so crawling into a creature's lair with the drone can end with a dead feed. |

<!-- END GENERATED -->
