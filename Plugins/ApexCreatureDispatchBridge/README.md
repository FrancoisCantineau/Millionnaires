# ApexCreatureDispatchBridge

The control room follows it without knowing: surges on the dispatch log when it wakes, moves and leaves. A team out
in the zone it enters loses success chance, takes stress and says so on the radio.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ApexCreatureDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/ApexCreature`, `Plugins/InteractionContracts`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UApexCreatureDispatchBridge` | Apex creature -> Dispatch (the control room feels it move): - waking, and each move, are written on the dispatch log as unexplained surges; - a team out in the zone it enters loses some success chance, takes a fright,... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ApexCreatureDispatch.Radio.`

<!-- END GENERATED -->
