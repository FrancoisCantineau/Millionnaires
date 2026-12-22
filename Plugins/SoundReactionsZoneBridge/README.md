# SoundReactionsZoneBridge

Zone volumes tell Sound Reactions which area the listener is in: reverb and default floor of each zone. Disable it and every place resounds the same.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/SoundReactionsZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/SoundReactions`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USoundReactionsZoneBridge` | Sound Reactions asks the zone volumes which area the listener is in (reverb, default floor). |

<!-- END GENERATED -->
