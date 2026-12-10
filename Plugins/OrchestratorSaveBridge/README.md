# OrchestratorSaveBridge

Saves the GameplayOrchestrator world state through SaveFramework (global record "OrchestratorWorldState").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrchestratorSaveBridge`, `Plugins/SaveFramework`, `Plugins/GameplayOrchestrator`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrchestratorSaveBridge` | BRIDGE GameplayOrchestrator <-> SaveFramework. |

<!-- END GENERATED -->
