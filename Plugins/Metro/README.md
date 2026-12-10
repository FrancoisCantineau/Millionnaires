# Metro

Spline-based metro / train lines: line component (train registry, arrival ETAs, hold/release), stations that snap to the spline, head train with accel/brake/dwell state machine, chained wagons with door events. No game dependency.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Metro`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UMetroLineComponent` | Placed on the same Actor as a metro line's spline (the "SplineOwner" trains reference). |
| `USplineFollowerComponent` | Moves its owning Actor along a spline, handling acceleration, braking into stations, and dwell time. |

### Actors to place or subclass

| Class | |
|---|---|
| `AMetroStation` | A placeable stop point for a metro/train line. |
| `AMetroWagon` | A trailing wagon for a metro/train. |

<!-- END GENERATED -->
