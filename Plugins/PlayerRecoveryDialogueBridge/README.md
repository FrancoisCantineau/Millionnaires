# PlayerRecoveryDialogueBridge

Subtitles of the crew relay: who went down and who takes over (on the black screen), the first words of the one taking over, a crew member saved, nobody left.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerRecoveryDialogueBridge`, `Plugins/GameplayCore`, `Plugins/DialogueSystem`, `Plugins/PlayerRecovery`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerRecoveryDialogueBridge` | Says the crew relay in the radio subtitles. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Crew.Relay.Down`, `Crew.Relay.NobodyLeft`, `Crew.Relay.Saved`, `Crew.Relay.ShipName`, `Crew.Relay.TakeOver1`, `Crew.Relay.TakeOver2`, `Crew.Relay.TakeOver3`

<!-- END GENERATED -->
