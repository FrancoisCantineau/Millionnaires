# ProvisionsZoneBridge

Food still lying in the zones spoils with the rules of Provisions, and becomes compost in the same zone.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ProvisionsZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/Provisions`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UProvisionsZoneBridge` | PROJECT GLUE between Provisions and ZoneResources: what waits in the zones goes bad too, slowly in cold stores that have power, faster elsewhere. |

<!-- END GENERATED -->
