# EnemyAI

Reusable enemy AI: one AI controller (sight + hearing perception feeding the blackboard with target, last known location, visibility and confidence), behavior tree tasks/services/decorators (look around, flee until hidden, first reaction, choose and use GAS abilities, disappear...), look-at and disappear components, visibility helpers.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/EnemyAI`, `Plugins/GameplayCore`, `Plugins/CombatCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UDisappearComponent` | Shared "how to disappear" implementation — add to ANY enemy that needs this capability. |
| `ULookAtComponent` | Reusable "where should this character look" component — add it to ANY Pawn/Character, regardless of class hierarchy or skeleton, and wire your AnimGraph's Look At node to GetLookAtTarget()/GetLookAtAlpha(). |
| `UNoiseEmitterComponent` | Makes its owner audible to AI hearing (AIPerception hearing sense): footsteps whose loudness follows the movement speed (sprinting is loud, crouch-walking is almost silent), landings, and any noise reported from Bluep... |

### Actors to place or subclass

| Class | |
|---|---|
| `AEnemyAIController` | The one AI controller for enemies. |

### Interfaces to implement

| Class | |
|---|---|
| `IAIBehaviorTreeSource` | Implemented by pawns that choose their own behavior tree (used by AEnemyAIController when its own BehaviorTreeAsset is empty). |

### Blueprint function libraries

| Class | |
|---|---|
| `UVisibilityLibrary` | "Can they see it?" helpers shared by AI code. |

<!-- END GENERATED -->
