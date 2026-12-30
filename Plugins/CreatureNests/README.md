# CreatureNests

Nests that grow and spread through zones over time, and that the player (or a team) has to destroy.
Works in any game with zones as gameplay tags and a clock (GameplayCore): a survival base, a
roguelike floor that rots while you are away, a stealth game's hive.

- **Simulation** (`UCreatureNestSubsystem`, game instance, saved as record `CreatureNests`): each nest
  has a kind (`UCreatureNestDefinition`), a zone, a growth 0..1 on the game clock (Seed -> Growing ->
  Mature), a health that heals, and mature nests try to spread to their zone or a linked zone
  (Project Settings > Game > Creature Nests: `ZoneLinks`, `MaxNestsPerZone`, `MaxNests`). Growth
  multipliers per nest or per zone come from bridges (light, power cuts).
- **Pressure**: every live nest weighs on its zone by stage (`GetZonePressure`, `GetInfestedZones`).
  Bridges turn it into zone danger, eaten stocks, creature aggression, Dispatch offers.
- **Abstract and placed**: a nest without a site lives in its zone only. Place
  `ACreatureNestSite` actors **by hand** where nests make sense; when a level is loaded, waiting nests of
  the site's zone take free sites and `ACreatureNestActor` shows them (scaled with growth, lets
  creatures out of sight of the player, defenders when hurt, found when the player sees it).
- **Damage by kind** (`Nest.Damage.Fire`, `.Explosion`, `.Light`, `.Impact`, `.Purge`) with a multiplier
  per kind in the definition. Any engine `Apply Damage` works (`UCreatureNestDamageType` sets the kind),
  `ApplyNestDamage` from Blueprint, `UCreatureNestHazardComponent` on a flare / fuel fire / charge,
  `UCreatureNestLibrary::DamageNestsInRadius`, `DamageNestsInZone` for abstract purges.
- **Events**: delegates and bus `Event.Nest.Seeded / Grew / Matured / Spread / Damaged / Destroyed /
  Discovered / CreatureSpawned` (`CreatureNestsTags.h`).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CreatureNests`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UCreatureNestHazardComponent` | Put it on anything that should hurt nests nearby: a lit flare (Light), a burning fuel puddle or an incendiary grenade (Fire), a demolition charge (Explosion, Burst). |

### Actors to place or subclass

| Class | |
|---|---|
| `ACreatureNestActor` | What the player sees of a nest: spawned by its site, scaled with growth, hurt by any damage (engine Apply Damage, ApplyNestDamage, hazards, bridges), finds itself when the player looks at it, and lets creatures out (o... |
| `ACreatureNestSite` | A place where a nest can sit: placed BY HAND in a level (a dark corner of a duct, behind the cold room shelves, under a ceiling). |

### Data assets to create

| Class | |
|---|---|
| `UCreatureNestDefinition` | A kind of nest: how fast it grows, how it spreads, how tough it is against fire, explosives, light or bullets, how much it weighs on its zone, what comes out of it. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestSubsystem` | Every nest of the game (survives level changes, saved as global record "CreatureNests"). |

### Blueprint function libraries

| Class | |
|---|---|
| `UCreatureNestLibrary` | Blueprint helpers for anything that hurts nests (grenades, fuel fires, flares, bridges). |

### Project Settings pages

| Class | |
|---|---|
| `UCreatureNestsSettings` | Project Settings > Game > Creature Nests. |

### Gameplay tags it defines

`Event.Nest`, `Event.Nest.CreatureSpawned`, `Event.Nest.Damaged`, `Event.Nest.Destroyed`, `Event.Nest.Discovered`, `Event.Nest.Grew`, `Event.Nest.Matured`, `Event.Nest.Seeded`, `Event.Nest.Spread`, `Nest.Damage`, `Nest.Damage.Explosion`, `Nest.Damage.Fire`, `Nest.Damage.Impact`, `Nest.Damage.Light`, `Nest.Damage.Purge`, `Nest.Kind`

### Console commands

`nests.clear`, `nests.damage`, `nests.debug`, `nests.grow`, `nests.list`, `nests.reveal`, `nests.seed`

<!-- END GENERATED -->
