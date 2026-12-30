# CrewRelayChoice

When the player goes down and several people could take over, the player chooses who: a black screen with their names, what they are good at, what holds them back and the state they are in. The clock goes on meanwhile; without an answer the fittest goes. Keyboard, mouse and gamepad. Without this plugin the fittest always goes.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/CrewRelayChoice`, `Plugins/GameplayCore`, `Plugins/PlayerRecovery`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewRelayChoiceSubsystem` | Shows the choice of the crew relay (UCrewRelaySubsystem::ShowChoice) and gives the answer back. |

### Widgets

| Class | |
|---|---|
| `UCrewRelayChoiceWidget` | Black screen, one line per person, and under the list what there is to know about the one selected. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`CrewRelayChoice.Keys`, `CrewRelayChoice.KeysPad`, `CrewRelayChoice.Time`, `CrewRelayChoice.Title`

<!-- END GENERATED -->
