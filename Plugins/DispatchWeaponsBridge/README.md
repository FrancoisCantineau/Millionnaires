# DispatchWeaponsBridge

Bridge: the weapons in the player's hands go to the control room armory and back with their wear, so the crew leaves with the weapons the player found. Brings a placeable armory rack. Dispatch + InventoryWeapons.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchWeaponsBridge`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/WeaponSystem`, `Plugins/CombatCore`, `Plugins/InventorySystem`, `Plugins/InventoryWeapons`, `Plugins/Dispatch`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput, GameplayAbilities, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ADispatchArmoryRack` | The weapon rack of the control room, placed by hand (give it a mesh). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchWeaponsBridge` | Keeps the wear of weapons that pass between the player and the control room armory, whoever moves them (the armory rack, a terminal, a Blueprint): a weapon item taken from the armory arrives in the player's hands in t... |

### Blueprint function libraries

| Class | |
|---|---|
| `UDispatchWeaponsLibrary` | Hands <-> armory, for Blueprints and the armory rack. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Armory.Prompt.Empty`, `Armory.Prompt.Store`, `Armory.Prompt.Take`, `Armory.Prompt.Useless`

<!-- END GENERATED -->
