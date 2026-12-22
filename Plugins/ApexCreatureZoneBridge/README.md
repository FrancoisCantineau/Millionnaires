# ApexCreatureZoneBridge

Zone Volumes tell the apex creature where the player is, zone definitions give the names it is announced with, and
the zone it is in gets a danger modifier.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/ApexCreature`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureZoneBridge` | Zones <-> apex creature: - the Zone Volumes tell it where the player is, the zone definitions give the names it is announced with; - the zone it is in gets a danger modifier ("ApexCreature"): crews sent there risk more. |

<!-- END GENERATED -->
