# SurvivorsSabotageBridge

A survivor whose SurvivorId is a sabotage suspect can be the culprit: it leaves its hideout while it prepares an act (nobody answers, noted on the board), a survivor answering during an act gets an alibi, meeting one puts it on the board, the culprit is detained when caught and a wrongly accused survivor turns hostile. Adds the deal reward 'Sabotage testimony' (true, or a lie that frames someone; the culprit always lies).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/SurvivorsSabotageBridge`, `Plugins/GameplayCore`, `Plugins/Sabotage`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/Survivors`, `Plugins/InventorySystem`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USurvivorsSabotageBridge` | PROJECT GLUE between Survivors and Sabotage. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`SurvivorsSabotage.Note.NoAnswer`, `SurvivorsSabotage.Testimony`

<!-- END GENERATED -->
