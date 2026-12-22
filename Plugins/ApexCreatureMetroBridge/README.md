# ApexCreatureMetroBridge

Open metro tracks are paths for it: the zones of their stations are linked. When it travels that way, the stations at
both ends announce an abnormal voltage.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureMetroBridge`, `Plugins/GameplayCore`, `Plugins/Metro`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/ApexCreature`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureMetroBridge` | Metro <-> apex creature: the third rail carries it. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ApexCreatureMetro.Surge`

<!-- END GENERATED -->
