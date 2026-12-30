# WeaponSaveBridge

Bridge: saves the weapons a character carries and the ones lying around, each with its wear, repair ceiling, rounds, jam and quirks. WeaponSystem + SaveFramework.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/WeaponSaveBridge`, `Plugins/SaveFramework`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UWeaponSaveComponent` | Add it to a character with a Weapons Manager and a Persistent Actor component (SaveFramework): the weapons it carries are saved with it, each with its wear, repair ceiling, rounds, jam and quirks. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UWeaponPickupSaveSubsystem` | Saves the weapons lying around (record "WeaponPickups"): the ones taken do not come back, the ones dropped are where they fell, with their wear, rounds and quirks. |

<!-- END GENERATED -->
