# HydroponicsGrowthBridge

The level of organic growth in the farm's zone is its infestation. Weeding a bed or tending the farm pushes the growth back a little, for a few hours.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/HydroponicsGrowthBridge`, `Plugins/OrganicGrowth`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/Hydroponics`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsGrowthBridge` | PROJECT GLUE between Hydroponics and OrganicGrowth: the level of the growth in the zone of a farm is its infestation. |

### Project Settings pages

| Class | |
|---|---|
| `UHydroponicsGrowthSettings` | Project Settings > Game > Hydroponics: Growth. |

<!-- END GENERATED -->
