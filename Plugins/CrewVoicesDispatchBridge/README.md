# CrewVoicesDispatchBridge

The crew of the Dispatch is the cast of CrewVoices: who is at home and awake, and how stressed. The teams out there also use
their own words: the book is asked for `Dispatch.<list of UDispatchRadioLines>` (Dispatch.Departure, Dispatch.Panic...) in the
voice of the one who calls. Nothing new to say: the usual line of the Dispatch.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewVoicesDispatchBridge`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/CrewVoices`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewVoicesDispatchBridge` | The Dispatch crew as the cast of the crew voices: those in the ship and awake are at the microphone, their stress is their mood. |

<!-- END GENERATED -->
