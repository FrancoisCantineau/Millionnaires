# StealthDialogueBridge

Bridge: a voice on the player's radio is a noise too, quieter when crouched or hidden. Stealth + DialogueSystem.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StealthDialogueBridge`, `Plugins/GameplayCore`, `Plugins/Stealth`, `Plugins/SaveFramework`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/DialogueSystem`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStealthDialogueBridge` | Radio <-> stealth: a voice in the earpiece is heard around the player too. |

### Project Settings pages

| Class | |
|---|---|
| `UStealthRadioSettings` | Project Settings > Game > Stealth: Radio. |

<!-- END GENERATED -->
