# WeaponSaveBridge

Bridge: a component that saves the weapons a character carries (wear, repair ceiling, rounds, jam, quirks) with its Persistent Actor component. WeaponSystem + SaveFramework.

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

<!-- END GENERATED -->
