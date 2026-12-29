# PacingShipLifeBridge

When nothing has happened for too long, the ship plays one of its small events.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PacingShipLifeBridge`, `Plugins/ShipLife`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/PacingDirector`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPacingShipLifeBridge` | The living ship <-> pacing: when nothing has happened for too long, the ship plays one of its small events (those its own rules allow now), even in a refuge. |

<!-- END GENERATED -->
