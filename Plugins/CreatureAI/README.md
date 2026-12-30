# CreatureAI

Horror creatures on top of Enemy AI: a brain of modular behaviours picked by score, archetypes as data assets (frozen by light, shadow stalker, blind listener, lure...), player-view and light perception, shadow spot finder, threat director (pacing tokens, aggression, territories, rare signature creature). Publishes Event.Threat.* on the event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CreatureAI`, `Plugins/CombatCore`, `Plugins/GameplayCore`, `Plugins/LightSense`, `Plugins/EnemyAI`  
**Engine plugins:** EnhancedInput, GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UCreatureBrainComponent` | The creature's brain, on its AI controller (ACreatureAIController creates it). |
| `UCreatureComponent` | Makes a pawn a creature: which archetype it is and where it lives. |

### Actors to place or subclass

| Class | |
|---|---|
| `ACreatureAIController` | AI controller of creatures. |
| `ACreatureTerritoryVolume` | A creature's territory (its lair, its corridors). |

### Data assets to create

| Class | |
|---|---|
| `UCreatureArchetype` | Everything that makes a kind of creature: senses, speeds, attack, sounds and its behaviours. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureDirectorSubsystem` | The threat director: keeps fear paced instead of constant. |

### Blueprint function libraries

| Class | |
|---|---|
| `UCreaturePerceptionLibrary` | Perception rules shared by the brain, BT nodes and EQS tests. |
| `UCreatureSpotFinder` | Finds places for creatures around the player: hidden from the player's eyes, dark, near a corner, behind the player or in front of them, reachable. |

### Project Settings pages

| Class | |
|---|---|
| `UCreatureAISettings` | Project settings of Creature AI (Project Settings > Plugins > Creature AI): pacing of the threat director and the rare signature creature. |

### Gameplay tags it defines

`Creature.Archetype`, `Creature.Archetype.Lightbound`, `Creature.Archetype.Listener`, `Creature.Archetype.Mimic`, `Creature.Archetype.Signature`, `Creature.Archetype.Stalker`, `Creature.State.Ambush`, `Creature.State.Awakened`, `Creature.State.Emboldened`, `Creature.State.Frozen`, `Creature.State.Hidden`, `Creature.State.Hunting`, `Creature.State.Revealed`, `Creature.Token.Attack`, `Creature.Token.Reveal`, `Creature.Token.ShadowStep`, `Event.Atmosphere.BuildUp`, `Event.Atmosphere.Lull`, `Event.Atmosphere.Peak`, `Event.Threat.Attack`, `Event.Threat.Disturb`, `Event.Threat.Frozen`, `Event.Threat.Heard`, `Event.Threat.Hunting`, `Event.Threat.Killed`, `Event.Threat.Lost`, `Event.Threat.Lure`, `Event.Threat.Moved`, `Event.Threat.Noticed`, `Event.Threat.Reappeared`, `Event.Threat.Seen`, `Event.Threat.Spawned`, `Event.Threat.Wounded`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Mission.Aborted`, `Event.Mission.Failed`, `Event.Mission.PressureRaised`, `Event.Mission.Succeeded`

### Console commands

`creature.Aggression`, `creature.Pressure`, `creature.Signature`

<!-- END GENERATED -->
