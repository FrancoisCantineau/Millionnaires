# GameLoopChecks

Automatic tests that need several systems at once: the whole loop from a power cut to the reward, save and resume, a relay in the middle of a mission, a day on board. Nothing for the player: absent from the Shipping build.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/GameLoopChecks`, `Plugins/GameClockSaveBridge`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/MissionSaveBridge`, `Plugins/ShipMission`, `Plugins/RepairPointsMissionBridge`, `Plugins/RepairPoints`, `Plugins/InteractionContracts`, `Plugins/MissionShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/PlayerRecoveryMissionBridge`, `Plugins/PlayerRecovery`, `Plugins/Dispatch`, `Plugins/MissionCampaign`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

<!-- END GENERATED -->
