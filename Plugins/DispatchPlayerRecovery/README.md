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

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Mission.Aborted`, `Event.Mission.Failed`, `Event.Mission.Succeeded`

<!-- END GENERATED -->
