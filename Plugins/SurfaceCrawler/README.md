# SurfaceCrawler

Movement for small pawns that crawl on surfaces, and procedural spider legs. Engine only: works in any project.

## Surface Crawler Movement (`USurfaceCrawlerMovementComponent`)

Pawn movement component; the pawn's root should be a sphere (its radius is the crawler's size).

- **bCanClimb on** (spider): grips any surface. Walking into a wall climbs it, walking over an edge wraps around it, ceilings work the same. While gripping, gravity does not apply. `Hop()` lets go: the pawn then falls with the world gravity of its physics volume (so a zero-gravity volume makes it float) until it touches something it can grip.
- **bCanClimb off** (cart): stays on surfaces flatter than `MaxWalkableSlope`, falls off ledges.
- A **heading** (forward on the surface) is carried over every corner: forward on the floor becomes up the wall. Build input with `GetHeading()` / `GetHeadingRight()` and `AddMovementInput`; turn with `TurnHeading(Degrees)`.
- The root rotates with the surface (smoothed by `UpSmoothingSpeed`, collision does not wait) and the heading. Cameras attached to it follow.
- Surfaces whose actor or component has the tag `NoGrip` (glass, hot pipes) are never gripped; pawns are never climbed.
- Events: `OnSurfaceChanged` (corner, wall, ceiling), `OnLanded`, `OnLetGo`.

## Spider Legs (`USpiderLegsComponent`)

Attach to the body. Six (or eight) two-segment legs built from a mesh stretched along Z (default: engine cylinder). Feet stay planted on the surface and step in an arc when the body moved too far; a leg never steps while a neighbour is in the air (alternating gait); knees bend up and out (two-bone IK). Everything is in the body's frame, so it works on walls and ceilings. `SetLegsFrozen(true)` for a dead machine, `OnFootDown` for footstep sounds. Replace with a skeletal mesh later: nothing depends on it.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/SurfaceCrawler`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `USpiderLegsComponent` | Procedural spider legs made of simple meshes (two segments per leg), for a crawler without a skeletal mesh. |
| `USurfaceCrawlerMovementComponent` | Movement for a small pawn that crawls on surfaces. |

<!-- END GENERATED -->
