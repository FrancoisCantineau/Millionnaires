# RepairPointsMissionBridge

A repair point next to a Mission Objective component is broken while the running mission waits for that objective; repairing it completes the objective.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RepairPointsMissionBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsMissionBridge` | PROJECT GLUE between RepairPoints and ShipMission, for the actors that carry both a repair point and a Mission Objective component (the objective also gives the ship map its marker and route): - broken while the runni... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`RepairPointsMission.Bring`

<!-- END GENERATED -->
