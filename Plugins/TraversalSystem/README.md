# TraversalSystem

Context-driven traversal (vault, climb, crawl...) on top of ContextFramework.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/TraversalSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UTraversalComponent` | Lets a character use traversal actors (ladders, gaps, ducts): enters their context, moves along them and exits. |

### Actors to place or subclass

| Class | |
|---|---|
| `AClassicTraversalActor` | Traversal actor moved along step by step with forward and backward input (ladders, long gaps). |
| `AHugeGapTraversalActor` | A wide gap crossed step by step (planks, beams). |
| `ALadderActor` | A ladder: an interaction volume and instanced steps (count, spacing) climbed with the traversal component. |
| `AShortTraversalActor` | Traversal actor crossed in one montage (vault, small step). |
| `ASmallGapTraversalActor` | A small gap jumped over in one montage. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Traversal.Climb`

### Gameplay tags it defines

`Action.Move`, `Event.Traversal.Finished`, `Event.Traversal.Started`

<!-- END GENERATED -->
