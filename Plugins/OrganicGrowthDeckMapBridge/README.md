# OrganicGrowthDeckMapBridge

The ship map shows the growth: every infested area gets a zone state (source `Growth`) tinted by its level, with its stage and its living hearts in the room's info. The map is redrawn only when a level moves visibly or a stage or a heart changes.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthDeckMapBridge`, `Plugins/GameplayCore`, `Plugins/DeckMap`, `Plugins/OrganicGrowth`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthDeckMapBridge` | PROJECT GLUE between OrganicGrowth and DeckMap: every infested area gets a zone state (source "Growth"): tinted by its level (Danger01), with a note naming its stage and its living hearts. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`OrganicGrowthDeckMap.Hearts`, `OrganicGrowthDeckMap.Stage.Consumed`, `OrganicGrowthDeckMap.Stage.Creeping`, `OrganicGrowthDeckMap.Stage.Overgrown`, `OrganicGrowthDeckMap.Stage.Spores`

<!-- END GENERATED -->
