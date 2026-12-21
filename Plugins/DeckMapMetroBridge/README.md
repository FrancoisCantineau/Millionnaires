# DeckMapMetroBridge

The metro network on the deck maps: one "M" pin per station on the room of the plan that shows it
(`MapRoomId`), coloured by state; a pulsing danger pin per broken train; a track whose id is a link of the
plan blocks that link while it is locked, damaged or cut, so routes go around on foot.

Game texts: `DeckMapMetro.State.Open`, `.Dark`, `.Dormant`, `.Closed`, `DeckMapMetro.Train.Label` ({Train}),
`DeckMapMetro.Train.Detail` ({A}, {B}).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapMetroBridge`, `Plugins/Metro`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapMetroBridge` | PROJECT GLUE between the metro network and DeckMap: - one pin per station, on the room of the plan that shows it (station MapRoomId): "M", coloured by state (in service, no power, to restart, closed), the state as det... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DeckMapMetro.State.Closed`, `DeckMapMetro.State.Dark`, `DeckMapMetro.State.Dormant`, `DeckMapMetro.State.Open`, `DeckMapMetro.Train.Detail`, `DeckMapMetro.Train.Label`

<!-- END GENERATED -->
