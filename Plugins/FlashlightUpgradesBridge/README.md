# FlashlightUpgradesBridge

Bridge: workbench upgrades change the flashlight (battery capacity, drain, brightness, range, beam width, resistance to interference, low-battery flicker). Upgrades + Flashlight.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/FlashlightUpgradesBridge`, `Plugins/Flashlight`, `Plugins/SaveFramework`, `Plugins/GameplayCore`, `Plugins/Upgrades`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Gameplay tags it defines

`Stat.Flashlight.Battery`, `Stat.Flashlight.Beam`, `Stat.Flashlight.Brightness`, `Stat.Flashlight.Drain`, `Stat.Flashlight.FlickerThreshold`, `Stat.Flashlight.Range`, `Stat.Flashlight.Shielding`

<!-- END GENERATED -->
