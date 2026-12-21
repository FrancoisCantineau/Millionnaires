# CreatureNestsDispatchBridge

Nests -> Dispatch: teams out where a nest grows lose odds and gain stress (radio line), teams back from
a zone report its nests, known infestations heavy enough become purge offers (`PurgeMission`) and a
successful purge burns nests there; dispatch log lines. Tuning in `DefaultGame.ini`, section
`[/Script/CreatureNestsDispatchBridge.CreatureNestsDispatchBridge]`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CreatureNestsDispatchBridge`, `Plugins/GameplayCore`, `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/CreatureNests`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCreatureNestsDispatchBridge` | Nests -> Dispatch (the crew feels the infestation, and can fight it): - a nest that grows, matures or spreads where a team is out costs that team some success chance and stress, with a radio line; - a team coming back... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CreatureNestsDispatch.Radio.Grew.`, `CreatureNestsDispatch.Radio.Report.`

<!-- END GENERATED -->
