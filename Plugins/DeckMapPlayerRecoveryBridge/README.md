# DeckMapPlayerRecoveryBridge

Shows downed crew members on the deck maps. Without a mission route, the map leads to the nearest one; while carrying a body, to the closest infirmary bed.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapPlayerRecoveryBridge`, `Plugins/GameplayCore`, `Plugins/PlayerRecovery`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapPlayerRecoveryBridge` | Downed crew members on the deck maps (source "Crew"): a marker on each body, a route to the nearest one (under the mission's own route), or to the closest infirmary bed while carrying (over it: the wounded do not wait). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Crew.Map.Down`, `Crew.Map.GoToBed`, `Crew.Map.GoToBody`

<!-- END GENERATED -->
