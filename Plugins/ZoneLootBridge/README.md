# ZoneLootBridge

FPS loot drawn from the same finite zone stocks as the Dispatch: a fridge in the kitchen holds food while the kitchen still has some, a locker in a looted zone is empty. Items declare what they are with a Zone Loot fragment. Disable it and containers use their own loot tables.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ZoneLootBridge`, `Plugins/InventorySystem`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/LootSystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZoneLootProviderSubsystem` | The loot system's zone provider, backed by ZoneResources. |

### Project Settings pages

| Class | |
|---|---|
| `UZoneLootSettings` | Project Settings > Game > Zone Loot. |

<!-- END GENERATED -->
