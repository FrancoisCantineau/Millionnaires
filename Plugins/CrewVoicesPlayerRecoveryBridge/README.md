# CrewVoicesPlayerRecoveryBridge

Tells CrewVoices who the player controls, and makes them talk around the bodies of the crew relay: `Body.Found` when one comes
in sight for the first time, `Body.Carried` when it is lifted.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewVoicesPlayerRecoveryBridge`, `Plugins/PlayerRecovery`, `Plugins/GameplayCore`, `Plugins/CrewVoices`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewVoicesPlayerRecoveryBridge` | The crew relay and the voices: - the crew talks to whoever the player controls, and never as them; - situation "Body.Found" when the player first sees a body within reach of the lamp, "Body.Carried" when they take it... |

<!-- END GENERATED -->
