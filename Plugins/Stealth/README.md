# Stealth

Hiding from whatever listens and watches: exposure (light, lamp, stance, speed), a noise meter, a breath to hold, hiding spots to get into, small things to throw as a lure, noisy or quiet floors, background hum that covers quiet noises. Starts by itself on the player; saved. It decides nothing about who notices: an AI asks it, through a bridge.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Stealth`, `Plugins/SaveFramework`, `Plugins/LightSense`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UHidingSpotComponent` | A place to hide: a locker, the space under a bed, behind a panel. |
| `UStealthComponent` | How well a character hides, and what it can do about it. |

### Actors to place or subclass

| Class | |
|---|---|
| `AHidingSpot` | A ready-made hiding spot: a body, a door that swings when somebody gets in or out, and the spot itself. |
| `ANoiseSurfaceVolume` | A floor that changes how loud steps are: grating and broken glass give the player away, a carpet or moss covers them. |
| `AThrowableProp` | Something small to pick up and throw: the noise it makes landing draws attention there, not to who threw it. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStealthSubsystem` | Starts by itself: gives a Stealth component to whoever the player controls, and changes noises before anything hears them (noisy floors, the hum of machines covering the quiet ones). |
| `UThrowableSaveSubsystem` | Things to throw lying in the levels: taken = gone, thrown = lying where it landed. |

### Project Settings pages

| Class | |
|---|---|
| `UStealthSettings` | Project Settings > Game > Stealth. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Stealth.Hide`, `Stealth.HideIn`, `Stealth.PickUp`, `Stealth.Throwable`

### Gameplay tags it defines

`Action.Breath`, `Action.Throw`, `Event.Stealth.Breath`, `Event.Stealth.BreathHeld`, `Event.Stealth.Found`, `Event.Stealth.Gasp`, `Event.Stealth.Hid`, `Event.Stealth.Impact`, `Event.Stealth.Left`, `Event.Stealth.NoisyFloor`, `Event.Stealth.Thrown`

### Console commands

`stealth.carry`, `stealth.status`

<!-- END GENERATED -->
