# OnboardingDialogueBridge

Onboarding lines are said on DialogueSystem's radio (`UCommsSubsystem`): one speaker at a time, by priority, with the radio's subtitles, and the same hint is never queued twice. Speakers are mapped by id (`FOnboardingLine::SpeakerId`) in Project Settings > Game > Onboarding Voices: a `UDialogueSpeaker`, a channel tag by name (`Comms.ShipAI`...), a priority.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingDialogueBridge`, `Plugins/DialogueSystem`, `Plugins/GameplayCore`, `Plugins/Onboarding`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOnboardingRadioRouter` | Sends onboarding lines to the world's radio (UCommsSubsystem). |

### Project Settings pages

| Class | |
|---|---|
| `UOnboardingVoicesSettings` | Project Settings > Game > Onboarding Voices: onboarding speakers on DialogueSystem's radio. |

<!-- END GENERATED -->
