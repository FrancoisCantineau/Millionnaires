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
| `UContextCameraComponent` | Moves the camera to the setup of the active context (offset, FOV, lag) and blends between contexts. |
| `UContextComponent` | The character's context stack (walk, ladder, crawl, vehicle...): pushes and pops contexts and broadcasts the active one. |
| `UContextInputRouterComponent` | Applies the input mapping of the active context and routes its input actions to the current receiver (IInputReceiverInterface). |
| `UContextRequestResolver` | The only component in ContextFramework allowed to call UContextComponent::AddContext / RemoveContext in response to an external request. |
| `UContextTransitionComponent` | Plays the enter and exit montages when a context starts or ends, and holds input until they finish. |

### Data assets to create

| Class | |
|---|---|
| `UContextCameraSetupDataAsset` | Camera setup of a context: offset, field of view, lag and blend time. |
| `UContextDataAsset` | Definition of a context: its tag, input mapping, camera setup, blocked actions and the state tags it gives the character. |
| `UContextInputMappingDataAsset` | Input mapping of a context: which input actions it enables and the gameplay tag each one is forwarded as. |

### Interfaces to implement

| Class | |
|---|---|
| `IContextNotifyReceiver` | Interface for interactable objects |

<!-- END GENERATED -->
