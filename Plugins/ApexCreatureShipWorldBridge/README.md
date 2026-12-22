# ApexCreatureShipWorldBridge

The ship's current. A zone whose lights are cut is closed to the apex creature (it starves there); lamps near it
surge, a lamp it drank dies for a while, and it may leave a power cut behind. In a level without zone volumes, the
nearest lamp tells which zone the player is in.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/ApexCreature`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureLampBridge` | Apex creature -> placed lamps (ALightBase): - near it, or around the player during the omens, lamps surge: brighter, in slow waves, never dimmer (the Stalker makes them sputter, this one overfeeds them); - a lamp it d... |
| `UApexCreatureShipWorldBridge` | The ship's current <-> apex creature (level loaded or not): - while an incident cuts the lights of a zone, that zone is closed to it: it does not enter, and starves if it is there. |

<!-- END GENERATED -->
