# OrganicGrowthPassagesBridge

The growth blocks and opens passages.

- Bulkheads of every zone at `SealStage` (Consumed by default) are sealed with the reason `Passage.Seal.Growth`. A bulkhead that must stay usable lists other Accepted Reasons. Burning the zone back unseals them.
- When the growth eats a breach open (`Event.Growth.BreachOpened`), the passages carrying one of its link tags open for good (a grille falls behind the eaten panel).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthPassagesBridge`, `Plugins/GameplayCore`, `Plugins/Passages`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/OrganicGrowth`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthPassagesBridge` | PROJECT GLUE between OrganicGrowth and Passages. |

### Project Settings pages

| Class | |
|---|---|
| `UOrganicGrowthPassagesSettings` | Project Settings > Game > Organic Growth: Passages. |

### Gameplay tags it defines

`Passage.Seal.Growth`

<!-- END GENERATED -->
