# OnboardingDeckMapBridge

Onboarding actions **Map Route** (draw the way to a room or a zone on the ship map, or clear it) and **Map Marker** (put or remove a pin). The map's clicks are published on the event bus (`Event.DeckMap.RoomClicked`, `Event.DeckMap.MarkerClicked`, Name = id), so a lesson can see that the player used the map.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OnboardingDeckMapBridge`, `Plugins/DeckMap`, `Plugins/GameplayCore`, `Plugins/Onboarding`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOnboardingDeckMapEvents` | Publishes the map's clicks on the event bus, so a lesson can see that the player used the map. |

### Gameplay tags it defines

`Event.DeckMap.MarkerClicked`, `Event.DeckMap.RoomClicked`

<!-- END GENERATED -->
