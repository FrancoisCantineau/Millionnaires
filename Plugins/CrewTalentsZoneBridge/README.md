# CrewTalentsZoneBridge

Fears and habits work in first person too: tells CrewTalents what the zone around the player is like (dark, cramped, cold...).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CrewTalentsZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/CrewTalents`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewTalentsZoneBridge` | PROJECT GLUE between CrewTalents and ZoneResources: the traits of the zone volume the player stands in are the surroundings of the member they play. |

<!-- END GENERATED -->
