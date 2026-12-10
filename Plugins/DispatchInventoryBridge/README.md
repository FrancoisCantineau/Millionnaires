# DispatchInventoryBridge

Inventory items in the Dispatch: weapons and tools with a Dispatch Gear fragment can equip crew members, items with a Dispatch Supply fragment become control room stores (canned food -> Resource.Food), and the player can deposit or take items at the control room armory. Disable it to keep the Dispatch's own gear assets only.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchInventoryBridge`, `Plugins/InventorySystem`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchInventoryBridgeSubsystem` | Installs the inventory loadout service in the Dispatch. |

### Blueprint function libraries

| Class | |
|---|---|
| `UDispatchInventoryLibrary` | Control room armory and stores, for Blueprints (a locker, a supply hatch, a terminal). |

<!-- END GENERATED -->
