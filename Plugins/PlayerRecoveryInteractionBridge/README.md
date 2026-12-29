# PlayerRecoveryInteractionBridge

Carry a downed crew member with the interact key: every body gets a "Carry" prompt (once searched, if it can be), then "Put down", or "Lay on the bed" next to an infirmary recovery point, which saves them.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerRecoveryInteractionBridge`, `Plugins/GameplayCore`, `Plugins/InteractionSystem`, `Plugins/InteractionContracts`, `Plugins/PlayerRecovery`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UBodyCarryInteractionComponent` | The interact key on a downed crew member's body: carry it, put it down, lay it on an infirmary bed. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerRecoveryInteractionBridge` | Gives every downed crew member's body its interactions (UBodyCarryInteractionComponent). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Crew.Prompt.Carry`, `Crew.Prompt.LayOnBed`, `Crew.Prompt.PutDown`

<!-- END GENERATED -->
