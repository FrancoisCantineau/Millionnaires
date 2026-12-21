# DispatchMetroBridge

Dispatch teams ride the metro. Every open station reachable by an open route from `HomeStation` makes
missions to its zone (and sub-zones) travel faster both ways (`TravelTimeMultiplier`, through
`UDispatchSubsystem::SetTravelTimeMultiplier`, source "Metro"). A team setting off there says it on the
radio; the network's announcements (not the arrivals) go on the dispatch log.

Settings: `DefaultGame.ini`, `[/Script/DispatchMetroBridge.DispatchMetroBridge]`. Game texts:
`DispatchMetro.Radio.Ride` ({Agent}, {Station}), `DispatchMetro.Log` ({Text}).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchMetroBridge`, `Plugins/Metro`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/Dispatch`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchMetroBridge` | PROJECT GLUE between the metro network and the Dispatch: - every station reachable by an open route from HomeStation makes missions to its zone (and its sub-zones) travel faster, both ways (TravelTimeMultiplier); a cu... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DispatchMetro.Log`, `DispatchMetro.Radio.Ride`

<!-- END GENERATED -->
