# AccessControl

Keys, badges, door codes and forced locks. A lock component makes any lockable actor (door, locker, safe) openable with a key item (hierarchical key ids: a master key opens a whole wing), a code learned by reading a document, a noisy tool (crowbar) or a remote event (power restored). Unlocked locks and learned codes are saved.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/AccessControl`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UAccessLockComponent` | The lock of an actor implementing ILockableInterface (AShipDoor, ALootContainer, a hatch...). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAccessSubsystem` | What the player knows (door codes, passwords: Knowledge.Code.Infirmary...) and which locks are open for good. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Access.DefaultLockName`, `Access.Prompt.Force`, `Access.Prompt.Forcing`, `Access.Prompt.Locked`, `Access.Prompt.LockedHint`, `Access.Prompt.TypeCode`, `Access.Prompt.TypeKnownCode`, `Access.Prompt.UseKey`

### Gameplay tags it defines

`Access.Method.Code`, `Access.Method.Force`, `Access.Method.Key`, `Access.Method.Remote`, `Event.Access.Denied`, `Event.Access.Forcing`, `Event.Access.Unlocked`, `Event.Knowledge.Learned`, `Item.Tool.Crowbar`

<!-- END GENERATED -->
