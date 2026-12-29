# Flashlight

Battery-powered flashlight component: spot light attached to the owner's camera, battery drain and recharge, toggle input, a dimmed beam that lasts longer, a noisy hand crank for when the battery is low. Add it to a character in Blueprint.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Flashlight`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UFlashlightEquipmentComponent` | A battery-powered flashlight carried by its owner. |

### Gameplay tags it defines

`Action.Flashlight.Crank`, `Action.Flashlight.Dim`, `Action.Flashlight.Toggle`, `Event.Flashlight.BatteryEmpty`, `Event.Flashlight.BatteryLow`, `Event.Flashlight.Crank`, `Event.Flashlight.Dimmed`, `Event.Flashlight.Off`, `Event.Flashlight.On`, `Event.Flashlight.Recharged`, `Event.Threat.Disturb`

<!-- END GENERATED -->
