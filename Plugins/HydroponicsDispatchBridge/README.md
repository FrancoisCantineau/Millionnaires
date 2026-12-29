# HydroponicsDispatchBridge

Offers three Dispatch missions when a farm needs hands: restart it, tend it (weeds, dead beds, compost taken from the stores), harvest it. Tending is not offered while a harvest waits.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/HydroponicsDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/Hydroponics`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsDispatchBridge` | PROJECT GLUE between Hydroponics and Dispatch: the crew can restart a known farm, tend it (dead beds cleared, crops fed with the compost of the stores) and pick what is ripe before it withers. |

### Project Settings pages

| Class | |
|---|---|
| `UHydroponicsDispatchSettings` | Project Settings > Game > Hydroponics: Dispatch. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HydroponicsDispatch.Log.NoPower`, `HydroponicsDispatch.Log.Restarted`, `HydroponicsDispatch.Log.Tended`

<!-- END GENERATED -->
