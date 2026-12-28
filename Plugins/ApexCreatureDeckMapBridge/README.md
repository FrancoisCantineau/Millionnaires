# ApexCreatureDeckMapBridge

The ship map tints the zone it is in, with the note "Unexplained power surge". It never says what causes it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureDeckMapBridge`, `Plugins/GameplayCore`, `Plugins/DeckMap`, `Plugins/ApexCreature`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureDeckMapBridge` | Apex creature -> ship map: the zone it is in shows a power surge (tinted, with a note). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ApexCreatureDeckMap.Surge`

<!-- END GENERATED -->
