# AtmosphereZoneBridge

Every zone volume gets the ambience of its zone (and its variant without power) from a table in the config: no ambience volume to place by hand. Ambience volumes placed by hand win. Disable it and only those are heard.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/AtmosphereZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/Atmosphere`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAtmosphereZoneBridge` | Zone volumes -> ambiences: each AZoneVolume gets an ambience volume of the same shape at runtime, with the profile the config gives to its zone (the most precise line wins). |

<!-- END GENERATED -->
