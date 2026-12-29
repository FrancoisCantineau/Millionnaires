# PlayerRecoverySaveBridge

Saves the crew relay: which crew member the player controls, the bodies waiting in each level (global record "CrewRelay") and what each body still has on it (record "Actor.Crew.<id>").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerRecoverySaveBridge`, `Plugins/SaveFramework`, `Plugins/PlayerRecovery`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerRecoverySaveBridge` | Saves the crew relay (UCrewRelaySubsystem) with SaveFramework: - global record "CrewRelay": the controlled crew member and the bodies of every level, carried over from one level to the next; - each body gets its own "... |

<!-- END GENERATED -->
