# MetroShipWorldBridge

Metro and the ship's incidents.

- `UMetroShipWorldBridge` (world): every placed line whose `ZoneType` is reached by an incident affecting
  transit (`Incident.AffectsSystem.Transit`, e.g. a power cut) is held, released when the last one ends.
- `UMetroIncidentBridge` (game instance), on the metro network:
  - a station whose zone loses power (`Incident.AffectsSystem.Power`) goes dark: trains run through it,
    its speakers are silent, its console cannot restart it;
  - a track whose zone is reached by a transit incident is cut (trains wait at the station before it);
  - `DamagingIncidents` (hull breach, fire) damage the tracks of their zone: closed until repaired;
  - a broken train / damaged track raises `BreakdownIncidentTag` / `TrackDamageIncidentTag` (dashboard,
    maps, Dispatch repair offers through `DispatchShipWorldBridge` RepairRules); resolving it repairs the
    metro, repairing on site resolves it. Optional incident definitions give them a title.

Settings: `DefaultGame.ini`, `[/Script/MetroShipWorldBridge.MetroIncidentBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MetroShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Metro`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMetroIncidentBridge` | PROJECT GLUE between the metro NETWORK and the ship's incidents (both live on the game instance): - a station loses power when an incident cutting power (Incident.AffectsSystem.Power) reaches its zone: it goes dark an... |
| `UMetroShipWorldBridge` | PROJECT GLUE between Metro and ShipWorld. |

<!-- END GENERATED -->
