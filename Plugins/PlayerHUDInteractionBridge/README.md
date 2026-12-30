# PlayerHUDInteractionBridge

Bridge: what the player can do with what they look at, with its key, in place of the prompt widget of the Interaction component. Disable it and that widget comes back. Choose the input action in Project Settings > Game > Player HUD Interaction. PlayerHUD + InteractionSystem.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDInteractionBridge`, `Plugins/InteractionSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Project Settings pages

| Class | |
|---|---|
| `UPlayerHUDInteractionSettings` | Project Settings > Game > Player HUD Interaction. |

<!-- END GENERATED -->
