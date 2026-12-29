# PacingZoneBridge

In the refuge zones (the control room), the director never sends a scare or a creature to fill a silence.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PacingZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/PacingDirector`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPacingZoneBridge` | Zones <-> pacing: the Zone Volumes tell when the player is in a refuge. |

<!-- END GENERATED -->
