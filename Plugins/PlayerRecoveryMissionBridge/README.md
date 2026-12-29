# PlayerRecoveryMissionBridge

The crew relay and missions: when the player falls on the way back with the repair done, the repair log stays on the body and must be fetched before the mission ends.

- Without it, the relay starts in the control room with the mission succeeded at once: falling would be the fastest way home.
- Going near the body is enough: no need to carry it.
- No dead end: a body that is gone (found by a Dispatch team, destroyed) or `GiveUpSeconds` without fetching it end the wait.
- To undo: untick **Log Stays On Body** (Project Settings > Game > Repair Log), or disable the plugin.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerRecoveryMissionBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/PlayerRecovery`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerRecoveryMissionBridge` | The player fell with the repair done: the repair log stays on the body (UMissionRunSubsystem::SetReturnHolder, the holder is the crew id) until the next one goes near it, the body is gone, or the ship gives up. |

### Project Settings pages

| Class | |
|---|---|
| `URepairLogSettings` | Project Settings > Game > Repair Log. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Crew.RepairLog.Fetch`, `Crew.RepairLog.Found`, `Crew.RepairLog.GiveUp`, `Crew.RepairLog.Left`

<!-- END GENERATED -->
