# AccessibilitySoundBridge

Writes on screen what Sound Reactions plays, for players who do not hear it. `Sound` of a rule (Project Settings > Accessibility) is the
id of an event or a voice in the sound table. A sound too far away or too faint to be played is not written.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/AccessibilitySoundBridge`, `Plugins/SoundReactions`, `Plugins/GameplayCore`, `Plugins/Accessibility`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAccessibilitySoundBridge` | Tells the sounds written on screen what Sound Reactions plays: only what is really heard, where it is heard. |

<!-- END GENERATED -->
