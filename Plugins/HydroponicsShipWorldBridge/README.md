# HydroponicsShipWorldBridge

A power cut in the farm's zone puts out lights and pumps. `Incident.Water` stops the pumps' supply. Fire and hull breaches damage the crops once, when they start (never again when a save is loaded).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/HydroponicsShipWorldBridge`, `Plugins/ShipWorld`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/Hydroponics`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsShipWorldBridge` | PROJECT GLUE between Hydroponics and ShipWorld: a power cut puts out the lights and the pumps of the farms it reaches, a water incident stops their water, a fire or a breach hurts the crops once. |

### Project Settings pages

| Class | |
|---|---|
| `UHydroponicsShipWorldSettings` | Project Settings > Game > Hydroponics: Ship World. |

### Gameplay tags it defines

`Incident.Fire`, `Incident.HullBreach`, `Incident.Water`

<!-- END GENERATED -->
