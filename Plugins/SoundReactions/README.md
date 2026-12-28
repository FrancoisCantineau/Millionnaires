# SoundReactions

Gives a game its sounds from data, without touching the systems that make them: event bus events play sounds (at the event, on its sender, on the listener, far away), actors get voices heard before they are seen (loops, intervals, footsteps by surface, following a value of the actor), empty sound slots of placed actors are filled with defaults, areas get their reverb. Nearest voices only, muffled by walls through the sounds' attenuation. Disable it and the game is silent again, nothing else changes.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/SoundReactions`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `USoundReactionSet` | The sounds of a game or of a part of it (one set for the ship, one for a DLC...). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USoundReactionsSubsystem` | Plays the sets of Project Settings > Sound Reactions in the world: - events of the bus (FSoundEventReaction); - voices of actors near the listener (FSoundActorVoice), the nearest ones only; - default sounds in the emp... |

### Project Settings pages

| Class | |
|---|---|
| `USoundReactionsSettings` | Project Settings > Game > Sound Reactions. |

### Console commands

`sounds.debug`, `sounds.distance`, `sounds.list`, `sounds.mute`, `sounds.play`

<!-- END GENERATED -->
