# NeedsNoise

A starving player's stomach growls now and then: a noise the AI hears, and `Event.Need.Growl` on the bus for sounds and subtitles. Nothing to set up.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/NeedsNoise`, `Plugins/GameplayCore`, `Plugins/NeedsSystem`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UNeedsNoiseSubsystem` | Hunger gives the player away: famished, the stomach growls now and then, loud enough for a creature nearby. |

### Project Settings pages

| Class | |
|---|---|
| `UNeedsNoiseSettings` | Project Settings > Game > Needs: Noise. |

### Gameplay tags it defines

`Event.Need.Growl`

<!-- END GENERATED -->
