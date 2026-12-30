# DeckMapShipWorldBridge

Shows ShipWorld incidents on the deck maps: power cuts darken the zone, other incidents make it pulse red, with a note.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapShipWorldBridge` | PROJECT GLUE between ShipWorld and DeckMap: every active incident with a zone becomes a zone state on the maps (source "ShipWorld"). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DeckMapShipWorld.Incident`, `DeckMapShipWorld.PowerCut`

<!-- END GENERATED -->
