# InventoryWeapons

Weapons as items, between InventorySystem and WeaponSystem: a weapon item found in a locker goes in the hands already worn, with a few rounds and sometimes a quirk; ammo items reload the weapons from the bags. Disable it and weapons use their own reserve.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/InventoryWeapons`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/CombatCore`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInventoryAmmoSourceComponent` | Add it to the character that carries the weapons (the player, a crew member): its weapons reload from the ammo items (UAmmoItemFragment) found in every inventory of that character. |
| `UWeaponItemReceiverComponent` | Add it to a character with inventories and a Weapons Manager: a weapon item (UWeaponItemFragment) that enters one of its inventories becomes a weapon in its hands, as long as there is room for it (MaxCarriedWeapons). |

<!-- END GENERATED -->
