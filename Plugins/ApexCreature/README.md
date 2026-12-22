# ApexCreature

One rare creature for the whole game, not tied to a place: it sleeps, gets hungry with the game clock, wakes
somewhere, hops from zone to zone (level loaded or not), and when it is where the player is, announces itself
before it takes a body. It leaves when fed, starved, driven off or bored. Everything about it is data
(`ApexCreatureDefinition`); its body is any pawn with its own AI. Saved.

1. Create an `ApexCreatureDefinition` (pawn class, rarity, omens) and set it in Project Settings > Game >
   Apex Creature, with the zone links it can follow and the zones it never enters.
2. Tell it where the player is: a bridge calls `AddZoneResolver`. With no zone link at all it needs nothing:
   it comes straight to the player.
3. Its AI calls `NotifyDrank` when it feeds and `NotifyTouched` when it catches the player; weapons call `Repel`.
4. Optional: `ApexLureLamp` / `ApexLureComponent` (decoys), `ApexGlowComponent` (a body made of light, hides a
   placeholder model; added at spawn if missing).

Everything else reads `GetPresence01`, `GetZone`, the native delegates or the bus events `Event.Apex.*`.
In Millionnaires it is La Veilleuse: `Docs/Veilleuse/README.md`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ApexCreature`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UApexGlowComponent` | The light of the apex creature: a cold glow from inside its body, breathing slowly, brighter as it feeds, going out when it leaves. |
| `UApexLureComponent` | Something the apex creature wants more than the player: a work lamp, a flare, a running generator. |

### Actors to place or subclass

| Class | |
|---|---|
| `AApexLureLamp` | A work lamp on its own battery, switched on and off by hand: light it, walk away in the dark, and the creature goes there first. |

### Data assets to create

| Class | |
|---|---|
| `UApexCreatureDefinition` | The apex creature as data: how rare it is, how it travels, how it announces itself, when it leaves. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureSubsystem` | The one rare creature of the game (lives on the game instance, saved as "ApexCreature"). |

### Project Settings pages

| Class | |
|---|---|
| `UApexCreatureSettings` | Project Settings > Game > Apex Creature. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ApexCreature.Lamp.Empty`, `ApexCreature.Lamp.Off`, `ApexCreature.Lamp.On`

### Gameplay tags it defines

`Event.Apex.Drank`, `Event.Apex.Left`, `Event.Apex.Manifested`, `Event.Apex.Moved`, `Event.Apex.Near`, `Event.Apex.Stirring`, `Event.Apex.Touched`, `Event.Apex.ZoneDrained`

### Console commands

`apex.debug`, `apex.leave`, `apex.near`, `apex.reset`, `apex.show`, `apex.status`, `apex.wake`

<!-- END GENERATED -->
