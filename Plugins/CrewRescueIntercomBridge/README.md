# CrewRescueIntercomBridge

Lost crewmates call the control room on the intercom from the box nearest to them (their distress line as the opening, their caller profile for the answers). A missed call counts as unanswered (past the crewmate's Max Unanswered Calls it is taken); an answered one resets the count. Calls stop once the crewmate is found, hired or taken. Their voices feed the intercom's memory, which impostors replay.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewRescueIntercomBridge`, `Plugins/GameplayCore`, `Plugins/Intercom`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/CrewRescue`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewRescueIntercomBridge` | PROJECT GLUE between CrewRescue and Intercom. |

<!-- END GENERATED -->
