# CreatureNestsLightSenseBridge

Light -> nests: the light reaching each loaded nest is measured with LightSense; from the definition's
`LightHarmLux` the nest is hurt (`Nest.Damage.Light`) and grows slower. Tuning in `DefaultGame.ini`,
section `[/Script/CreatureNestsLightSenseBridge.CreatureNestsLightSenseBridge]` (`LuxScale` to calibrate).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsLightSenseBridge`, `Plugins/LightSense`, `Plugins/CreatureNests`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsLightSenseBridge` | Light -> nests: every Interval, the light reaching each loaded nest is measured with LightSense (level lights, the flashlight, flares with a light component; walls block it). |

<!-- END GENERATED -->
