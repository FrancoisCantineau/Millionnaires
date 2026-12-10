# DeckMap

Stylised 3D map of a building, ship or dungeon, floor by floor: rooms as extruded shapes on stacked decks, links, route finding, live markers and zone states pushed by other plugins, a UMG widget (orbit, zoom, deck focus, click) and a ready-made screen widget. Data imported from a plan JSON. Game-agnostic.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/DeckMap`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UDeckMapTargetComponent` | Shows its actor on the maps (a quest item, a crew member to find, a door to repair...). |

### Data assets to create

| Class | |
|---|---|
| `UDeckMapDefinition` | A map: decks (floors) of rooms, the links between rooms, and how the map sits in the world. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapSubsystem` | What the maps of this world show on top of their plan. |

### Widgets

| Class | |
|---|---|
| `UDeckMapScreenWidget` | A ready-made map screen: the 3D map on the left; on the right where you are, the current objective, the way to it step by step (with deck changes), the selected room and its markers, and an optional panel of yours (th... |
| `UDeckMapView` | The 3D map widget: decks stacked and pulled apart, rooms as extruded shapes, the player, the route to the current target, markers and zone states from UDeckMapSubsystem. |

### Project Settings pages

| Class | |
|---|---|
| `UDeckMapSettings` | Project Settings > Game > Deck Map. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DeckMap.AllDecks`, `DeckMap.Arrived`, `DeckMap.ObjectiveHeader`, `DeckMap.OpenDetail`, `DeckMap.RouteHeader`, `DeckMap.SelectionHeader`

### Gameplay tags it defines

`Action.Map.Back`, `Action.Map.Confirm`, `Action.Map.DeckDown`, `Action.Map.DeckUp`, `Action.Map.NextTarget`, `Action.Map.Orbit`, `Action.Map.Pan`, `Action.Map.PreviousTarget`, `Action.Map.RotateLeft`, `Action.Map.RotateRight`, `Action.Map.ToggleAllDecks`, `Action.Map.Zoom`, `Action.Map.ZoomIn`, `Action.Map.ZoomOut`

<!-- END GENERATED -->
