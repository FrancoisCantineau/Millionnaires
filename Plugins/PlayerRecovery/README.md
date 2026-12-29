# PlayerRecovery

What happens when the player goes down, without game over. Crew relay (UCrewRelaySubsystem): during a mission, take over the next crew member (roster from ICrewRosterProvider or the settings), the body stays to be looted and carried (UBodyCarrierComponent) to an infirmary ARecoveryPoint. Otherwise wake up at the best ARecoveryPoint (URecoveryComponent), the ship clock moves on. Death triggers it through the RecoveryCombat bridge.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/PlayerRecovery`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UBodyCarrierComponent` | Carries a downed crew member's body (UCrewMemberComponent down) on the shoulder. |
| `UCrewMemberComponent` | Identity of a playable crew member (on each crew pawn Blueprint). |

### Actors to place or subclass

| Class | |
|---|---|
| `ACrewRelayStart` | Where the next crew member starts when the controlled one goes down (the control room door). |
| `ARecoveryPoint` | Where a knocked-out player wakes up (infirmary bed, crew bunk, control room couch). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCrewRelaySubsystem` | Crew relay: in an important mission, when the controlled crew member goes down, the player takes over the next one (from the roster provider, Dispatch, or the fallback roster) who starts at an ACrewRelayStart. |

### Interfaces to implement

| Class | |
|---|---|
| `ICrewRosterProvider` | Who can take over when the controlled crew member goes down. |

### Project Settings pages

| Class | |
|---|---|
| `UPlayerRecoverySettings` | Project Settings > Game > Player Recovery. |

### Gameplay tags it defines

`Event.Crew.BodyRestored`, `Event.Crew.MemberDown`, `Event.Crew.MemberRecovered`, `Event.Crew.Relay`, `Event.Player.KnockedOut`, `Event.Player.Recovered`

### Console commands

`crew.allow`, `crew.carry`, `crew.down`, `crew.drop`, `crew.wakeup`

<!-- END GENERATED -->
