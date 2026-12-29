# DispatchInventoryBridge

Inventory items in the Dispatch: weapons and tools with a Dispatch Gear fragment can equip crew members, items with a Dispatch Supply fragment become control room stores (canned food -> Resource.Food), and the player can deposit or take items at the control room armory. Disable it to keep the Dispatch's own gear assets only.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchInventoryBridge`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/Dispatch`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ADispatchSupplyLocker` | A crate of the control room, placed by hand (give it a mesh): it hands out one kind of item from the Dispatch stores. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchInventoryBridgeSubsystem` | Installs the inventory loadout service in the Dispatch. |

### Blueprint function libraries

| Class | |
|---|---|
| `UDispatchInventoryLibrary` | Control room armory and stores, for Blueprints (a locker, a supply hatch, a terminal). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`SupplyLocker.Prompt.Empty`, `SupplyLocker.Prompt.Take`

<!-- END GENERATED -->
