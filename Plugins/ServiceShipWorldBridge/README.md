# ServiceShipWorldBridge

Service automata lose their mains when a ship power cut (`UIncidentManager::IsPowerCut`) reaches their zone: their *Power Zone* and *Power Floor*, or the zone they walk in when *Track Zone From Location* is on (needs `ServiceZoneBridge`). They run on battery if they have one, then freeze, and reboot when the power is back. Automata without a zone never lose the mains.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ServiceShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/ServiceAutomata`, `Plugins/Consumables`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UServiceShipWorldBridge` | PROJECT GLUE between ServiceAutomata and ShipWorld. |

<!-- END GENERATED -->
