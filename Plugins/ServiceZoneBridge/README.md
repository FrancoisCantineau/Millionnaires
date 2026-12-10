# ServiceZoneBridge

Service automata and zone resources. The step **Take Zone Resource** draws from the zone's finite stocks before a dispenser or a bartender serves (put it before *Give Item* / *Apply Consumable*): the crew mess coffee machine runs dry when the mess has no coffee left, like the Dispatch and the loot. Also tells the automata which zone a place is in (Zone Volumes), for walking robots that track their zone.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ServiceZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/ServiceAutomata`, `Plugins/Consumables`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UServiceZoneBridge` | PROJECT GLUE between ServiceAutomata and ZoneResources: tells the automata which zone a place is in (the Zone Volumes of ZoneResources), for robots with Track Zone From Location. |

<!-- END GENERATED -->
