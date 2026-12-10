# GameClockSaveBridge

Saves the game clock (GameplayCore) through SaveFramework (global record "GameClock").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/GameClockSaveBridge`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UGameClockSaveBridge` | Saves the game clock (UGameClockSubsystem, GameplayCore) with SaveFramework, as the global record "GameClock". |

<!-- END GENERATED -->
