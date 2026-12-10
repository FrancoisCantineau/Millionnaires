# TerminalsShipWorldBridge

Terminal commands for the ship (tags Terminal.Command.Ship.*): cut, restore, toggle power in a zone (restoring only cuts made from a terminal by default: a real fault needs a repair on site), reroute power from a payer zone to another, open and close ship doors, list the incidents. Terminals lose power with their zone and their signal during the incidents listed in the settings.

All game text keys (Project Settings > Game > Game Texts): `TerminalsShipWorld.AlreadyCut`, `TerminalsShipWorld.AlreadyOn`, `TerminalsShipWorld.Cut`, `TerminalsShipWorld.Door.Closed`, `TerminalsShipWorld.Door.NoPower`, `TerminalsShipWorld.Door.Opened`, `TerminalsShipWorld.Fault`, `TerminalsShipWorld.NoIncident`, `TerminalsShipWorld.NoSource`, `TerminalsShipWorld.PayerDark`, `TerminalsShipWorld.RerouteUndone`, `TerminalsShipWorld.Rerouted`, `TerminalsShipWorld.Restored`, `TerminalsShipWorld.Severity.Critical`, `TerminalsShipWorld.Severity.Major`, `TerminalsShipWorld.Severity.Minor`, `TerminalsShipWorld.Status.Active`, `TerminalsShipWorld.Status.Closed`, `TerminalsShipWorld.Status.NoPower`, `TerminalsShipWorld.Status.Nominal`, `TerminalsShipWorld.Status.Off`, `TerminalsShipWorld.Status.On`, `TerminalsShipWorld.Status.Open`, `TerminalsShipWorld.WholeShip`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/TerminalsShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Terminals`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalsShipWorldBridge` | PROJECT GLUE between Terminals and ShipWorld. |

### Project Settings pages

| Class | |
|---|---|
| `UTerminalsShipWorldSettings` | Project Settings > Game > Terminals - Ship World. |

### Gameplay tags it defines

`Terminal.Command.Ship.Door`, `Terminal.Command.Ship.Door.Close`, `Terminal.Command.Ship.Door.Open`, `Terminal.Command.Ship.Incidents`, `Terminal.Command.Ship.Power`, `Terminal.Command.Ship.Power.Cut`, `Terminal.Command.Ship.Power.Reroute`, `Terminal.Command.Ship.Power.Restore`, `Terminal.Command.Ship.Power.Toggle`

<!-- END GENERATED -->
