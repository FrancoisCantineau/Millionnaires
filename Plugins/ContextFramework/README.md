# ContextFramework

Context stack for a character: each context (walk, ladder, screen, challenge...) brings its input mapping, input receiver, camera setup, blocked actions and state tags. Input router, context camera, transitions, action blocking (IActionGateInterface).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ContextFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UActionComponent` | Says which actions (gameplay tags) the character may perform right now: contexts block or allow actions, with block counters. |
| `UContextCameraComponent` | Camera of the active context: look limits, neck-like head turn and focus on a target, blended from the context's camera setup. |
| `UContextComponent` | The character's context stack (walk, ladder, crawl, vehicle...): pushes and pops contexts and broadcasts the active one. |
| `UContextInputRouterComponent` | Applies the input mapping of the active context and routes its input actions to the current receiver (IInputReceiverInterface). |
| `UContextRequestResolver` | The only component in ContextFramework allowed to call UContextComponent::AddContext / RemoveContext in response to an external request. |
| `UContextTransitionComponent` | Plays the enter and end montages of a context when it starts or ends. |

### Data assets to create

| Class | |
|---|---|
| `UContextCameraSetupDataAsset` | Camera setup of a context: view target or not, blend time, yaw and pitch limits, neck turn limits and responsiveness. |
| `UContextDataAsset` | Definition of a context: tag, lifetime, state tags, blocked actions, speed multiplier, enter and end montages, camera setup and input mapping. |
| `UContextInputMappingDataAsset` | Input mapping of a context: its mapping context, and the gameplay tag and trigger events each input action is forwarded with. |

### Interfaces to implement

| Class | |
|---|---|
| `IContextNotifyReceiver` | Interface for interactable objects |

<!-- END GENERATED -->
