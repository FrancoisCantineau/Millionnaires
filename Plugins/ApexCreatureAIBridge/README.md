# ApexCreatureAIBridge

Gives the apex creature a CreatureAI brain that only perceives light. Two behaviours for its archetype:
`Seek Light` (walks to lures, lamps, and players who carry a light or stand in one; drinks; gropes around the last
lit place) and `Drain Touch` (catches a lit player, or one it bumps into). It also chooses where the creature
appears (behind a wall, with a real path), keeps the other creatures quiet around it, and turns weapon damage into
`Repel`. An archetype using these behaviours needs this plugin.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureAIBridge`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/LightSense`, `Plugins/CreatureAI`, `Plugins/EnemyAI`, `Plugins/ApexCreature`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureAIBridge` | Apex creature <-> creature AI and combat: - it appears on the navmesh, out of the player's sight behind a wall, with a real path to the player; - other creatures lie low around it: they stop hunting, attacking and lur... |

<!-- END GENERATED -->
