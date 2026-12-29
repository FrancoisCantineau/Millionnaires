# ShipMission

FPS mission run: a problem appears, leave the control room, objectives (repair), return. No countdown: a ship clock with escalation cues (voice lines, power cuts, pressure level) published on the gameplay event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/ShipMission`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UMissionObjectiveComponent` | Put it on the thing to repair (BP_RepairableEquipment, an electrical cabinet...). |

### Actors to place or subclass

| Class | |
|---|---|
| `AMissionAreaVolume` | A box that tells the mission when the player enters or leaves an area. |

### Data assets to create

| Class | |
|---|---|
| `UMissionDefinition` | One FPS mission: a problem appears on the dashboard, the player leaves the control room, completes the objectives (a repair...) and comes back. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMissionRunSubsystem` | Runs the current FPS mission: control room -> objectives -> control room. |

### Gameplay tags it defines

`Area.ControlRoom`, `Event.Mission.Aborted`, `Event.Mission.Cue`, `Event.Mission.Failed`, `Event.Mission.LeftStartArea`, `Event.Mission.Lost`, `Event.Mission.ObjectiveCompleted`, `Event.Mission.Offered`, `Event.Mission.PressureRaised`, `Event.Mission.Returning`, `Event.Mission.Reward`, `Event.Mission.Started`, `Event.Mission.Succeeded`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Shortcut.UnlockRequested`

### Console commands

`mission.abort`, `mission.advance`, `mission.complete`, `mission.fail`, `mission.start`, `mission.status`, `mission.take`

<!-- END GENERATED -->
