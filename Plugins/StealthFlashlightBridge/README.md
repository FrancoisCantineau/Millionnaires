# StealthFlashlightBridge

Bridge: a dimmed flashlight shows less. Stealth + Flashlight.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StealthFlashlightBridge`, `Plugins/Stealth`, `Plugins/SaveFramework`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/Flashlight`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStealthFlashlightBridge` | Flashlight <-> stealth: dimmed, the lamp gives the player away from less far. |

### Project Settings pages

| Class | |
|---|---|
| `UStealthFlashlightSettings` | Project Settings > Game > Stealth: Flashlight. |

<!-- END GENERATED -->
