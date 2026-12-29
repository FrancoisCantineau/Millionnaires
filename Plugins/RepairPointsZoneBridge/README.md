# RepairPointsZoneBridge

Tells on the dashboard where the parts of a mission can still be found: the nearest known zones that hold them, and the ones already emptied.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsZoneBridge`, `Plugins/GameplayCore`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/ShipMission`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsZoneBridge` | PROJECT GLUE between RepairPoints, ShipMission and ZoneResources: for each mission on the dashboard, where the parts of its repairs can still be found. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`RepairPointsZone.Empty`, `RepairPointsZone.Nowhere`, `RepairPointsZone.Where`

<!-- END GENERATED -->
