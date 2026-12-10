# CreatureShipWorldBridge

Power cuts that reach a creature territory's zone make the creatures bolder (director aggression boost) and wake the creatures living there. Lights going dark already free light-bound creatures by themselves (Light Sense reads the real lamps).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/LightSense`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureShipWorldBridge` | PROJECT GLUE between CreatureAI and ShipWorld. |

<!-- END GENERATED -->
