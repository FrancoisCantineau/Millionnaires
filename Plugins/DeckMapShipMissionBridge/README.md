# DeckMapShipMissionBridge

Shows the running FPS mission on the deck maps: pending objectives as markers, the route to the nearest one, then to the return area.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapShipMissionBridge`, `Plugins/ShipMission`, `Plugins/GameplayCore`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapShipMissionBridge` | PROJECT GLUE between ShipMission and DeckMap (source "Mission"). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DeckMapMission.GoBack`, `DeckMapMission.GoObjective`, `DeckMapMission.ReturnArea`

<!-- END GENERATED -->
