# ZeroGravityShipWorldBridge

Ship incidents that reach the gravity (`Incident.AffectsSystem.Gravity` in their systems, from the start or added by an escalation step) make the zero gravity volumes of their zone unstable (Minor) or weightless (Major, Critical). Resolving the incident brings gravity back at once. A **Gravity Generator Panel** repairs the `Incident.Gravity` failures of its zones; `ship.gravityfail` / `ship.gravityrestore` test it from the console. Disable it and incidents never touch the gravity.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ZeroGravityShipWorldBridge`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/SaveFramework`, `Plugins/ZeroGravity`, `Plugins/ContextFramework`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AGravityGeneratorPanel` | The gravity generator of one or more zones. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZeroGravityShipWorldBridge` | PROJECT GLUE between ZeroGravity and ShipWorld. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ZeroGravity.Panel.Repair`, `ZeroGravity.Panel.Running`

### Gameplay tags it defines

`Incident.AffectsSystem.Gravity`, `Incident.Gravity`

### Console commands

`ship.gravityfail`, `ship.gravityrestore`

<!-- END GENERATED -->
