# CreatureNestsZoneBridge

Nests -> ZoneResources: pressure becomes a danger modifier `CreatureNests` on the zone, nests eat the
zone's stocks every game hour (`DrainRules`), and sites without a zone take the zone volume they stand
in. Zone names on nest lines come from the zone definitions. Tuning in `DefaultGame.ini`, section
`[/Script/CreatureNestsZoneBridge.CreatureNestsZoneBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsZoneBridge`, `Plugins/GameplayCore`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/CreatureNests`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsZoneBridge` | Nests -> zones (one stock shared by the Dispatch and the player's loot): - each infested zone gets a danger modifier "CreatureNests" = pressure x DangerPerPressure (capped), so crews sent there come back worse and the... |

<!-- END GENERATED -->
