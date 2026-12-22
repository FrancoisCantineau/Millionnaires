# CreatureNestsShipWorldBridge

Ship incidents -> nests: zones whose lights are cut make their nests grow faster
(`DarkGrowthMultiplier`), and a fire incident burns its zone's nests every game hour. Works on nests of
unloaded levels too. Tuning in `DefaultGame.ini`, section
`[/Script/CreatureNestsShipWorldBridge.CreatureNestsShipWorldBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/CreatureNests`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsShipWorldBridge` | Ship incidents -> nests (works on abstract nests too, level loaded or not): - while an incident cuts the lights of a zone (power cut...), its nests grow DarkGrowthMultiplier times faster: a zone left in the dark rots;... |

<!-- END GENERATED -->
