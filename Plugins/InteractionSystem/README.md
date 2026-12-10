# InteractionSystem

Interaction component (focus trace, input, prompt widget) and prompt widget base.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/InteractionSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInteractionComponent` | Lets its owner (usually the player pawn) interact with what it looks at. |

### Widgets

| Class | |
|---|---|
| `UInteractionWidget` | Base widget of the interaction prompt: receives the focused target's display name and the interact key. |

### Gameplay tags it defines

`Action.Interact`

<!-- END GENERATED -->
