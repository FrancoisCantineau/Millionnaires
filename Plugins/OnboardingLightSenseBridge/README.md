# OnboardingLightSenseBridge

Onboarding condition **Player In Darkness**: LightSense measures the light at the player's head, ignoring the player's own lights (a flashlight on does not make the place lit). The moment to teach the flashlight, and with *Not*, the sign that the moment passed.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingLightSenseBridge`, `Plugins/LightSense`, `Plugins/Onboarding`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

<!-- END GENERATED -->
