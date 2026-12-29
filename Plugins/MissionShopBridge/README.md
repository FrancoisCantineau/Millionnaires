# MissionShopBridge

Pays the money of a successful mission into the player's pockets (currency item of ShopSystem). What does not fit is kept and paid as soon as there is room.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/MissionShopBridge`, `Plugins/GameplayCore`, `Plugins/InventorySystem`, `Plugins/SaveFramework`, `Plugins/ShopSystem`, `Plugins/InteractionContracts`, `Plugins/ShipMission`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionShopBridge` | Pays the money of a succeeded mission (Event.Mission.Reward, Magnitude) into the inventory of the player's pawn. |

### Project Settings pages

| Class | |
|---|---|
| `UMissionPaySettings` | Project Settings > Game > Mission Pay. |

<!-- END GENERATED -->
