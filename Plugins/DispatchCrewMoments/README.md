# DispatchCrewMoments

The Dispatch crew takes part in crew moments: members in the ship (available, recovering, resting = asleep), their stress (moments lower it), the control room stores (a meal eats rations), and sleep (Dispatch RestAgent).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchCrewMoments`, `Plugins/CrewMoments`, `Plugins/SaveFramework`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/Dispatch`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchCrewMomentsProvider` | PROJECT GLUE between Dispatch and CrewMoments: the Dispatch crew is the crew of the moments. |

<!-- END GENERATED -->
