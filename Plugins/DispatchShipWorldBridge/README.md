# DispatchShipWorldBridge

The Dispatch reads the ship's incidents: incidents are written on the dispatch log, teams out in a zone hit by an incident lose some success chance and gain stress, chosen incidents (power, fire, hull breach, gravity...) turn into repair offers aimed at their zone, and a successful repair resolves them. A team on its way to a problem fixed by someone else (the player, a panel, a terminal) turns back. Disable it and the Dispatch ignores the dashboard.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Dispatch`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchShipWorldBridge` | Ship incidents -> Dispatch (the dashboard and the crew finally talk): - every new incident is written on the dispatch log (system line); - each team out in a zone reached by a new incident (or by an escalation) loses... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DispatchShipWorld.Log.Incident`, `DispatchShipWorld.Log.Repaired`, `DispatchShipWorld.Radio.Incident.`, `DispatchShipWorld.Radio.NothingToFix`

<!-- END GENERATED -->
