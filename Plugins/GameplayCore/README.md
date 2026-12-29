# GameplayCore

Shared, dependency-free primitives used by every gameplay plugin: gameplay event bus and event context, input receiver contract (IInputReceiverInterface, FInputPressFilter), action gate contract (IActionGateInterface), one place to report the noises an AI can hear (UGameplayNoiseSubsystem), weighted random helpers.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UGameplayEventEmitterComponent` | Drop this on any actor that needs to publish events on the GameplayEventBus, without writing the GetGameInstance()->GetSubsystem<UGameplayEventBus>() boilerplate by hand every time (this is exactly what ARepairableEqu... |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UGameClockSubsystem` | The game's own clock: time that only moves while the game runs (stops when the game is paused, follows time dilation, can be sped up, slowed down or jumped forward). |
| `UGameplayBeatSubsystem` | "May I strike now?" Whatever is about to happen to the player on its own (a breakdown, a creature showing itself, a call, a sound in the dark) asks here first, so that one place can keep things from all happening at o... |
| `UGameplayEventBus` | Bus pub/sub per Gameplay Tag. |
| `UGameplayNoiseSubsystem` | The one way to make a noise the AI can hear. |

### Interfaces to implement

| Class | |
|---|---|
| `IActionGateInterface` | Something on an actor that can forbid an action (jump, interact, use...) for a while, for example ContextFramework's UActionComponent while a context blocks that action. |
| `IInputReceiverInterface` | Shared contract, lives in GameplayCore rather than in any single routing plugin (like ContextFramework) on purpose: a router plugin CALLS this interface without knowing who implements it, and any receiver plugin (Inpu... |

### Blueprint function libraries

| Class | |
|---|---|
| `UWeightedRandomLibrary` | Weighted random pick: an index drawn from a list of weights, from C++ and Blueprint. |

### Project Settings pages

| Class | |
|---|---|
| `UGameClockSettings` | Project Settings > Game > Game Clock. |
| `UGameTextSettings` | Project Settings > Game > Game Texts. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`GameClock.Display`

### Gameplay tags it defines

`Context.Challenge`, `Event.Clock.DayChanged`, `Event.Clock.HourChanged`, `Request.Context.Pop`, `Request.Context.Push`

### Console commands

`clock.advance`, `clock.advancehours`, `clock.scale`, `clock.status`, `text.list`

<!-- END GENERATED -->
