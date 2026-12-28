# OnboardingShipBridge

Plays the scenario cues of the tutorial in the ship: a cue cuts or restores the power of a zone, starts an incident or a mission. No level script needed.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingShipBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Onboarding`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOnboardingShipBridge` | Makes the scenario cues of Onboarding act on the ship: power cuts and missions (Project Settings > Onboarding - Ship). |

### Project Settings pages

| Class | |
|---|---|
| `UOnboardingShipSettings` | Project Settings > Game > Onboarding - Ship. |

<!-- END GENERATED -->
