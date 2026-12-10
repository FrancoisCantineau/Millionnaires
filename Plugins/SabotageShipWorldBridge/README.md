# SabotageShipWorldBridge

Sabotage acts become real ship incidents in their zone (power cut by default, any incident definition per act). While an act is prepared, an 'unauthorized access' alert may show on the dashboard (never when the culprit is the ship's AI: it covers itself). Repairing a sabotaged incident writes on the evidence board that it was no accident.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/SabotageShipWorldBridge`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/Sabotage`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USabotageShipWorldBridge` | PROJECT GLUE between Sabotage and ShipWorld. |

### Project Settings pages

| Class | |
|---|---|
| `USabotageShipWorldSettings` | Project Settings > Game > Sabotage Ship World. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`SabotageShipWorld.Note.Repaired`

<!-- END GENERATED -->
