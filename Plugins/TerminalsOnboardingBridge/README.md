# TerminalsOnboardingBridge

The tutorial keeps no help window: what it taught can be read again on a terminal. List entry `Terminal.Command.Guide.List` shows the lessons met so far (their title); choosing one prints its summary, with the current key names (`UOnboardingSubsystem::GetGuideLessons`). A lesson not met yet is not listed: nothing is spoiled.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsOnboardingBridge`, `Plugins/GameplayCore`, `Plugins/Onboarding`, `Plugins/SaveFramework`, `Plugins/Terminals`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsOnboardingBridge` | Registers the guide commands in the terminals. |

### Gameplay tags it defines

`Terminal.Command.Guide`, `Terminal.Command.Guide.List`, `Terminal.Command.Guide.Read`

<!-- END GENERATED -->
