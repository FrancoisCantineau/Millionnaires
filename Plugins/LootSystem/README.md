# LootSystem

Searchable containers (lockers, fridges, toolboxes, bodies...) filled on first opening from a loot table or from a zone provider (ILootZoneProvider: what can be found where). Weighted loot tables with sub-tables, container memory saved through SaveFramework, noise heard by the AI when searching, items injected into containers (keys, quest items).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/LootSystem`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `ULootableBodyComponent` | Makes a body searchable: a fallen crewmate, a dead passenger, a creature's victim. |

### Actors to place or subclass

| Class | |
|---|---|
| `ALootContainer` | A container the player searches: crew locker, fridge, toolbox, medical cabinet, desk drawer, passenger luggage, a body... |

### Data assets to create

| Class | |
|---|---|
| `ULootTable` | What can be found in a kind of container. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `ULootSubsystem` | Memory of the loot for the whole game: - the zone provider (see ILootZoneProvider) that knows what can be found where; - the state of every container (filled, opened, what is left), saved through SaveFramework (global... |

### Interfaces to implement

| Class | |
|---|---|
| `ILootZoneProvider` | Something that knows what can be found where (zones, stocks shared with other systems...). |

### Blueprint function libraries

| Class | |
|---|---|
| `ULootLibrary` | Rolling helpers, usable from C++ and Blueprint. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Loot.DefaultBodyName`, `Loot.DefaultContainerName`, `Loot.Prompt.CloseEmpty`, `Loot.Prompt.Empty`, `Loot.Prompt.Locked`, `Loot.Prompt.Open`, `Loot.Prompt.Search`, `Loot.Prompt.Searching`, `Loot.Prompt.SearchingBody`, `Loot.Prompt.Take`

### Gameplay tags it defines

`Container`, `Container.Body`, `Container.Crate`, `Container.Desk`, `Container.Fridge`, `Container.Locker`, `Container.Luggage`, `Container.Medical`, `Container.Safe`, `Container.Toolbox`, `Event.Loot.Empty`, `Event.Loot.InjectItem`, `Event.Loot.Locked`, `Event.Loot.Opened`, `Event.Loot.Taken`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.BodyRestored`, `Event.Crew.MemberDown`

<!-- END GENERATED -->
