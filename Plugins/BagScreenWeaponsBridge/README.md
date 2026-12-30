# BagScreenWeaponsBridge

The weapons carried, at the top of the bag screen: wear and rounds, take in hand, put away, unload, put down. A weapon left in the bag because the hands are full can be exchanged for the one in hand.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/BagScreenWeaponsBridge`, `Plugins/GameplayCore`, `Plugins/WeaponSystem`, `Plugins/InteractionContracts`, `Plugins/CombatCore`, `Plugins/InventorySystem`, `Plugins/InventoryWeapons`, `Plugins/BagScreen`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UBagScreenWeaponsBridge` | The weapons carried, first in the bag (actions Equip, Stow, Unload, Drop), and the exchange of a weapon left in the bag for the one in hand (action Exchange). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Bag.Drop.Failed`, `Bag.NoRoom`, `Bag.Weapon.Drop`, `Bag.Weapon.Equip`, `Bag.Weapon.Exchange`, `Bag.Weapon.HandsFull`, `Bag.Weapon.InHand`, `Bag.Weapon.Rounds`, `Bag.Weapon.State`, `Bag.Weapon.Stow`, `Bag.Weapon.Unload`

<!-- END GENERATED -->
