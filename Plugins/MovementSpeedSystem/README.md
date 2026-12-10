# MovementSpeedSystem

Tag-based movement speed profiles (walk, run, patrol, chase...) and stacking modifiers, shared between player and AI through a MovementSpeedConfig asset. Hold-to-run input for the player.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/MovementSpeedSystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `USpeedProfileComponent` | Named movement speeds for any character (player or enemy). |

### Data assets to create

| Class | |
|---|---|
| `UMovementSpeedConfig` | Shareable speed configuration — create one per "archetype" that needs distinct values (e.g. |

### Gameplay tags it defines

`Action.Sprint`

<!-- END GENERATED -->
