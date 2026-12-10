# ZoneResources

What can be found where, and how much is left. Game-agnostic: a zone is any `Zone.*` gameplay tag
(a ship section, a dungeon floor, a district). Shared by the Dispatch (crew sent to fetch food) and
the FPS loot (lockers): **one stock per zone and resource**, so if the player empties the kitchen,
the crew finds less food there and has to go further.

## Authoring

1. Create a **Zone Definition** data asset per zone (`UZoneDefinition`):
   - `ZoneTag` (`Zone.Food.Kitchen`). Zones are hierarchical: `Zone.Food` contains `Zone.Food.Kitchen`.
   - `TravelCost` (ship: minutes of walking from the control room), `Danger01`, `ZoneTraits`.
   - `Resources`: lines `Resource.Food.Preserved / 40 units / max 40 / regen 0 per day`.
   - `Fragments`: data other plugins add (loot tables via ZoneLootBridge, mission flavour...).
2. Assets are found automatically (Project Settings > Game > Zone Resources: discovery on, optional paths).
3. Place **Zone Volume** actors (boxes) in the levels so anything can ask which zone it stands in.

Tags shipped with the game: `Config/Tags/ZoneResources.ini` (`Resource.*`, `Zone.Trait.*`, planned ship zones).

## Runtime API (`UZoneResourceSubsystem`, game instance subsystem)

| Call | What |
|---|---|
| `GetStock(Zone, Resource, bIncludeChildZones)` | Units left. `Resource.Food` counts `Resource.Food.Fresh` too. |
| `TakeResource(Zone, Resource, Amount)` | Removes up to Amount, returns what was really taken (zone first, then child zones nearest first). |
| `AddResource(Zone, Resource, Amount)` | Adds (crew stash, delivery), cap respected. |
| `FindZonesWithResource(Query)` / `FindBestZoneWithResource` | "Where is there still food?" sorted Nearest / Richest / Safest / Balanced, with filters (within zone, excluded zones, traits, max danger, known only). |
| `GetDanger(Zone)` / `SetDangerModifier(Zone, Source, Value)` | Base danger + live modifiers (power cut, creature seen), parents apply to children. |
| `MarkZoneKnown` / `IsZoneKnown` | Discovery (zones not known at start). |
| `FindZoneAtLocation(Location)` | Zone of the Zone Volume containing a point (highest priority, then smallest). |
| `AdvanceDays(Days)` | Regeneration (call on day change). |
| `ResetAllStocks()` | New game. |

Events: `OnStockChanged`, `OnResourceDepleted`, `OnDangerChanged`, `OnZoneDiscovered`, `OnStocksRestored`.

Save: through SaveFramework, global record `ZoneResources` (amounts, danger modifiers, discoveries).
Caps and regen always come from the assets, so rebalancing applies to old saves.

## Depends on

SaveFramework (base plugin). Nothing else of the game.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ZoneResources`, `Plugins/SaveFramework`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AZoneVolume` | A box placed in a level that says "this space belongs to Zone X". |

### Data assets to create

| Class | |
|---|---|
| `UZoneDefinition` | One zone of the world: a room, a section, a deck, a dungeon floor. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZoneResourceSubsystem` | The memory of what is left where. |

### Project Settings pages

| Class | |
|---|---|
| `UZoneResourceSettings` | Project Settings > Game > Zone Resources. |

<!-- END GENERATED -->
