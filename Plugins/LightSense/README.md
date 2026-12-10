# LightSense

Analytic light measurement for gameplay: how much light reaches a point or an actor, computed from the real light components of the level (lamps, flashlights, sun), with occlusion. Power cuts, flicker and battery dimming count automatically. No rendering, no render targets.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/LightSense`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `ULightSenseComponent` | Measures, every UpdateInterval, how much light reaches its owner and tells when it becomes lit or dark (with hysteresis). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `ULightSenseSubsystem` | Answers "how much light reaches this point?" for gameplay (creatures frozen by light, stealth, tension), straight from the light components of the world: - point, spot, rect and directional lights; intensity units, co... |

### Blueprint function libraries

| Class | |
|---|---|
| `ULightSenseLibrary` | Blueprint shortcuts to the Light Sense subsystem of the world. |

### Project Settings pages

| Class | |
|---|---|
| `ULightSenseSettings` | Project settings of Light Sense (Project Settings > Plugins > Light Sense). |

<!-- END GENERATED -->
