# ProvisionsDispatchBridge

The crew eats the portions chosen in Provisions. Hunger adds stress and lowers the success of missions, fresh food relieves a little. Stored fresh food spoils when its cold store is off, and becomes compost.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ProvisionsDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/Provisions`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UProvisionsDispatchBridge` | PROJECT GLUE between Provisions and Dispatch: the portions change what the crew uses each day, the food of the stores goes bad (and becomes compost), short days make the crew hungry, and a hungry crew is afraid and fa... |

### Project Settings pages

| Class | |
|---|---|
| `UProvisionsDispatchSettings` | Project Settings > Game > Provisions: Dispatch. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ProvisionsDispatch.Log.Spoiled`, `ProvisionsDispatch.Term`

<!-- END GENERATED -->
