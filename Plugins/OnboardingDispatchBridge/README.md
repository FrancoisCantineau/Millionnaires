# OnboardingDispatchBridge

A scenario cue of the tutorial makes the crew ask for a resource: a first Dispatch offer appears right when the lesson needs it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/Onboarding`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOnboardingDispatchBridge` | Makes sure a crew mission is on the Dispatch board when the tutorial talks about it (Project Settings > Onboarding - Dispatch). |

### Project Settings pages

| Class | |
|---|---|
| `UOnboardingDispatchSettings` | Project Settings > Game > Onboarding - Dispatch. |

<!-- END GENERATED -->
