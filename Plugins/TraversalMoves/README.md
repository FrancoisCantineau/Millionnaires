# TraversalMoves

First-person traversal read from the level geometry, no animation needed: climb onto ledges (mantle, crouched if headroom is low), vault over low obstacles, catch a ledge in mid-air and hang, shimmy, climb or leap from it, free ladders (a volume put on any ladder mesh), sprint slide, prone crawl, coyote time and jump buffer, rolls and hard landings. Rule volumes forbid moves in an area. Event bus events and AI noises; filters let other plugins veto a move.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/TraversalMoves`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UTraversalMovesComponent` | First-person traversal read from the level geometry. |

### Actors to place or subclass

| Class | |
|---|---|
| `ATraversalLadderVolume` | A free first-person ladder: put this box on any ladder mesh (from a pack, a pipe rack, rungs welded on a wall). |
| `ATraversalRuleVolume` | Forbids some Traversal Moves inside its brush: no climbing onto the walls of the reactor room, no sliding on the slippery bridge, no prone in the shallow water... |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTraversalMovesSubsystem` | World registry of Traversal Moves: the characters using it, the rule volumes, and move filters added by other plugins (bridges) without this plugin knowing them. |

### Gameplay tags it defines

`Action.Crouch`, `Action.Jump`, `Action.Move`, `Action.Prone`, `Action.Sprint`, `Event.Traversal.Finished`, `Event.Traversal.GripSlipping`, `Event.Traversal.HardLanding`, `Event.Traversal.Started`, `Traversal.Move`, `Traversal.Move.JumpAssist`, `Traversal.Move.Ladder`, `Traversal.Move.LedgeHang`, `Traversal.Move.Mantle`, `Traversal.Move.Prone`, `Traversal.Move.Slide`, `Traversal.Move.Vault`

<!-- END GENERATED -->
