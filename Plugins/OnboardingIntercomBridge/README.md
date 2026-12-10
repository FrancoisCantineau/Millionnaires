# OnboardingIntercomBridge

Onboarding action **Intercom Call**: someone calls the control room from a box chosen by station name, else near an anchor, else near the player. Answering the intercom is learned by answering a real call (proof `Event.Intercom.Call.Answered`), and the caller's answers to the console's questions are part of the call.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingIntercomBridge`, `Plugins/Intercom`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/Onboarding`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

<!-- END GENERATED -->
