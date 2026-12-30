# CreatureNestsGrowthBridge

Nests and the organic growth feed each other. Nests grow faster in infested zones (up to `NestGrowthAtFull` in a consumed one). Nests speed the growth of their zone up (`GrowthPerPressure`, capped), and a mature nest brings spores to a clean zone, never past `SeedUpToLevel` (stains only: hearts and neighbours do the rest). A zone the growth has just swallowed hatches one nest (`HatchDefinition`) if it has none. Burning a zone back (fire, purge, repair; not a single membrane) burns its nests too. The growth torch burns the nests its flame touches (`TorchDamageScale`).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsGrowthBridge`, `Plugins/GameplayCore`, `Plugins/OrganicGrowth`, `Plugins/SaveFramework`, `Plugins/CreatureNests`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsGrowthBridge` | PROJECT GLUE between CreatureNests and OrganicGrowth: they feed each other. |

### Project Settings pages

| Class | |
|---|---|
| `UCreatureNestsGrowthSettings` | Project Settings > Game > Creature Nests: Organic Growth. |

<!-- END GENERATED -->
