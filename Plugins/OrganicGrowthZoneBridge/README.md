# OrganicGrowthZoneBridge

The growth spoils what is stored where it grows: from `SpoilFromStage` (Creeping), every growth step takes food, medicine and parts from the zone's stocks (units per game hour at level 1, scaled by the level). The zone's danger rises with the level (danger modifier `Growth`), so the Dispatch and anything that weighs zones sees it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/OrganicGrowth`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthZoneBridge` | PROJECT GLUE between OrganicGrowth and ZoneResources: stocks of an infested zone spoil every growth step (SpoilRules, scaled by the level), and its danger rises with the level (danger modifier "Growth", read by the Di... |

### Project Settings pages

| Class | |
|---|---|
| `UOrganicGrowthZoneSettings` | Project Settings > Game > Organic Growth: Zone Resources. |

### Gameplay tags it defines

`Resource.Food`, `Resource.Medical`, `Resource.Parts`

<!-- END GENERATED -->
