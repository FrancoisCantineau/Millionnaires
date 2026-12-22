# ApexCreatureFlashlightBridge

The flashlight as an omen: brighter beam, faster drain, the closer the creature. Being caught empties part of the
battery. The lamp's own values come back afterwards, and an upgrade bought meanwhile is kept.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureFlashlightBridge`, `Plugins/GameplayCore`, `Plugins/Flashlight`, `Plugins/SaveFramework`, `Plugins/ApexCreature`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureFlashlightBridge` | Apex creature -> the player's flashlight: the closer it is, the brighter the beam and the faster the battery goes (its first warning, and a trap: the light calls it). |

<!-- END GENERATED -->
