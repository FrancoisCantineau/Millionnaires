# InventoryWeapons

Bridge between InventorySystem and WeaponSystem: an Ammo item fragment and a component that lets weapons reload from the ammo carried in the owner's inventories. Disable it and weapons use their own reserve.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/InventoryWeapons`, `Plugins/WeaponSystem`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInventoryAmmoSourceComponent` | Add it to the character that carries the weapons (the player, a crew member): its weapons reload from the ammo items (UAmmoItemFragment) found in every inventory of that character. |

<!-- END GENERATED -->
