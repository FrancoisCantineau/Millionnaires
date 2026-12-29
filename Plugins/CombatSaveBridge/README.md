# CombatSaveBridge

Saves the health of the persistent actors (the player first) and the other attributes listed in Project Settings > Combat Save. Refuses to save while the player is dying.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/CombatSaveBridge`, `Plugins/SaveFramework`, `Plugins/CombatCore`  
**Engine plugins:** GameplayAbilities  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UAttributesSaveComponent` | Saves the attributes of its owner's ability system listed in Project Settings > Combat Save, with the owner's Persistent Actor component. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCombatSaveGuard` | No save while the player is dying: the file would hold a game that is lost. |

### Project Settings pages

| Class | |
|---|---|
| `UCombatSaveSettings` | Project Settings > Game > Combat Save. |

<!-- END GENERATED -->
