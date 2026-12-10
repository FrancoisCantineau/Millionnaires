# NeedsMovement

Needs and movement speed: a need stage adds a speed modifier (MovementSpeedSystem), and sprinting makes needs drain faster (UNeedMovementEffectComponent).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/NeedsMovement`, `Plugins/MovementSpeedSystem`, `Plugins/GameplayCore`, `Plugins/NeedsSystem`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UNeedMovementEffectComponent` | Links the owner's needs and its USpeedProfileComponent: - a need stage adds a speed modifier (weak when famished...), removed when the stage ends; - while sprinting, every need drains SprintDecayMultiplier times faster. |

### Gameplay tags it defines

`Status.Weak`

<!-- END GENERATED -->
