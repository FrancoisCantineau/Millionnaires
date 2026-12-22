# OrganicGrowth

A living growth that takes a level over, area by area, with game time.

- **Areas** are gameplay tags (`Zone.Technical.Ducts`). Each has a level from 0 (clean) to 1 (consumed) and a **stage**: Spores, Creeping, Overgrown, Consumed. Areas are listed in Project Settings > Organic Growth with their links (both ways), speed and maximum; an actor in `Zone.Quarter.Deck2` reads that area, or else its closest parent area.
- **It grows on the game clock** (GameplayCore), so it follows pauses, speed changes and time jumps. A **heart** makes its area grow; above `SpreadThreshold` an area feeds its neighbours; above `SelfSustainLevel` it keeps growing slowly on its own. An area with nothing feeding it withers.
- **Placed growth** reads its area through a **Growth Stage** component: it creeps in smoothly from `AppearStage` to `FullStage` (hidden, then a seedling, then its placed size; material scalar `Growth` 0..1; collision from `CollisionFrom`). Build the look in Blueprint and tag the primitives `Growth`.
  - **Growth Obstruction**: closes a doorway or a duct once the area is overgrown.
  - **Growth Breach**: a weak panel the growth eats through: it gives way for good and opens a new path (`LinkTags` for passages or shortcuts).
  - **Growth Heart**: the source; its death is saved and makes the area wither.
- **Fighting back**: growth can be **cut** (comes back after `CutRegrowHours`), **burnt** (stays away for `BurnRegrowHours` and takes a little of the area with it), hearts killed, whole areas **scorched** (`Scorch`: level down, no growth for a while). Damage kinds `Growth.Damage.Cut/Burn/Blunt/Pierce` with multipliers per object. The **Growth Torch** component is a hand torch with fuel (hold its input).
- Anyone can speed an area up or slow it down with a **rate multiplier** under its own source name (a bridge reading incidents, a mission, the weather).
- Everything is **saved** (global record `OrganicGrowth`): levels, scorch times, hearts, cleared objects, opened breaches. Torch fuel is saved with its owner.

Works in any game: a jungle that eats a base in a survival game, corruption spreading between rooms of a roguelike run (reset with `ResetGrowth`), a fungus in a station. In Millionnaires the bridges give it meaning: ship incidents and damage (OrganicGrowthShipWorldBridge), sealed bulkheads and opened passages (OrganicGrowthPassagesBridge), weapons (OrganicGrowthWeaponsBridge), the deck map (OrganicGrowthDeckMapBridge), spoiled stocks (OrganicGrowthZoneBridge), shortcuts (OrganicGrowthShortcutsBridge).

Console: `growth.list`, `growth.set <Area> <Level>`, `growth.seed <Area> [Amount]`, `growth.scorch <Area> [Amount] [Hours]`, `growth.advance <Hours>`, `growth.heart.kill <Id>`, `growth.reset`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/OrganicGrowth`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UGrowthStageComponent` | Makes an actor part of the growth: it reads the growth of its area and shows it. |
| `UGrowthTorchComponent` | A hand torch (a cutting torch, a small flamethrower) that burns the growth in front of its owner while its input is held. |

### Actors to place or subclass

| Class | |
|---|---|
| `AGrowthBreach` | A weak panel (a duct grille, a thin wall, a floor plate) that the growth slowly eats through: once its area reaches the Growth component's FullStage, the panel gives way for good and a new path opens (a shortcut the p... |
| `AGrowthHeart` | The source of the growth of an area: while it lives, its area grows (and, once overgrown, feeds its neighbours). |
| `AGrowthObstruction` | Growth that closes a doorway, a corridor or a duct once its area is overgrown: a membrane, a curtain of roots. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthSubsystem` | The growth of the whole game: one level (0..1) per area, that rises with game time. |

### Blueprint function libraries

| Class | |
|---|---|
| `UOrganicGrowthLibrary` | Blueprint helpers for Organic Growth (weapons, scripts, UI). |

### Project Settings pages

| Class | |
|---|---|
| `UOrganicGrowthSettings` | Project Settings > Game > Organic Growth. |

### Gameplay tags it defines

`Action.Growth.Torch`, `Event.Growth`, `Event.Growth.BreachOpened`, `Event.Growth.Cleared`, `Event.Growth.HeartDestroyed`, `Event.Growth.Regrown`, `Event.Growth.Scorched`, `Event.Growth.Spread`, `Event.Growth.StageChanged`, `Event.Growth.Torch.Empty`, `Event.Growth.Torch.Started`, `Event.Growth.Torch.Stopped`, `Growth.Damage.Blunt`, `Growth.Damage.Burn`, `Growth.Damage.Cut`, `Growth.Damage.Pierce`, `Growth.Stage.Consumed`, `Growth.Stage.Creeping`, `Growth.Stage.None`, `Growth.Stage.Overgrown`, `Growth.Stage.Spores`

### Console commands

`growth.advance`, `growth.heart.kill`, `growth.list`, `growth.reset`, `growth.scorch`, `growth.seed`, `growth.set`

<!-- END GENERATED -->
