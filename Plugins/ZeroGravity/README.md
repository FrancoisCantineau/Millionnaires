# ZeroGravity

Areas that lose their gravity. A **Zero Gravity Volume** is placed around a room, a corridor, a whole zone or an elevator shaft; its state is Normal, **Unstable** (gravity cuts out and slams back at random, with a warning event just before it returns) or **Off**. Anyone asks for a state on an area tag through `UZeroGravitySubsystem` under its own source name (an incident bridge, a script, the console); areas are hierarchical and the worst request wins.

- **Characters** with a **Zero Gravity Movement** component float: the player pulls along surfaces, pushes off (Jump), grabs and brakes (Crouch held), and has small suit thrusters with a reserve that refills on contact (Sprint held, no direction = stabilise). The camera never rolls. Hard impacts fire `Event.Gravity.Impact`.
- **AI bodies** either float clumsily toward their path (Float) or keep their weight as if nothing happened (Cling); `PushOff` launches either one (a creature leaping across the room).
- **Objects**: every physics-simulated body inside a weightless volume (props, dropped items, ragdolls) loses its gravity and drifts with a small push and spin; props with a **Zero Gravity Prop** component start simulating first. Everything falls when gravity returns.
- Nothing is saved here: whoever asks for a state restores it (the ship bridge re-applies saved incidents).

Works in any game with `ACharacter` pawns. The bridges give it meaning in Millionnaires: incidents (ZeroGravityShipWorldBridge), creatures (ZeroGravityCreatureBridge), weapon recoil (ZeroGravityWeaponsBridge), impact damage (ZeroGravityCombatBridge).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ZeroGravity`, `Plugins/ContextFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UZeroGravityMovementComponent` | Makes a character float when its area loses gravity (Zero Gravity Volume). |
| `UZeroGravityPropComponent` | Lets a prop that normally sits still (chair, cup, crate, papers, a pickup) lift off when its area loses gravity. |

### Actors to place or subclass

| Class | |
|---|---|
| `AZeroGravityVolume` | An area whose gravity can fail. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UZeroGravitySubsystem` | Gravity of every area of the level. |

### Gameplay tags it defines

`Action.Crouch`, `Action.Jump`, `Action.Move`, `Action.Sprint`, `Event.Gravity`, `Event.Gravity.Body.Grounded`, `Event.Gravity.Body.Weightless`, `Event.Gravity.Impact`, `Event.Gravity.Lost`, `Event.Gravity.Restored`, `Event.Gravity.StateChanged`, `Event.Gravity.Warning`

### Console commands

`gravity.clear`, `gravity.list`, `gravity.set`

<!-- END GENERATED -->
