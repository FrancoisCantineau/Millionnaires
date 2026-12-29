# DispatchDeckMapBridge

Shows the Dispatch on the deck maps: offers and teams out by zone, missing crew; clicking an offer or a team opens its Dispatch details.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchDeckMapBridge`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchDeckMapBridge` | PROJECT GLUE between Dispatch and DeckMap (marker source "Dispatch"): - each open offer is a marker on its target zone (Kind Offer), each team out a marker on its zone with the crew names and the stage (Kind Team), ea... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DispatchDeckMap.Missing`, `DispatchDeckMap.Offer`, `DispatchDeckMap.OfferDetail`, `DispatchDeckMap.Returning`, `DispatchDeckMap.Traveling`, `DispatchDeckMap.Working`

<!-- END GENERATED -->
