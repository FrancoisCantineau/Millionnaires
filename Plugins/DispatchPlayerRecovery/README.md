# DispatchPlayerRecovery

When the player's crew member goes down during an important mission, the next one taken over comes from the Dispatch crew (available, not hurt, not too scared). The fallen one is missing until the body is brought back to the infirmary. Disable it and Player Recovery uses its fallback roster.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchPlayerRecovery`, `Plugins/GameplayCore`, `Plugins/PlayerRecovery`, `Plugins/Dispatch`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchCrewRosterProvider` | The Dispatch crew as Player Recovery's roster. |

### Project Settings pages

| Class | |
|---|---|
| `UDispatchPlayerRecoverySettings` | Project Settings > Game > Dispatch Player Recovery. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Crew.Relay.State`

<!-- END GENERATED -->
