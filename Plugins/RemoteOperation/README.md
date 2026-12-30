# RemoteOperation

Remote-controlled machines (drones, carts, androids) driven with a **held controller plugged into a port**. The player never leaves their body:

- **Screen view**: the camera blends onto the port's screen, which shows the machine's camera like an old CRT feed (low resolution, choppy, tinted, scanlines, static growing as the signal weakens) with an on-screen display: name, REC clock, battery, signal bars, damage, warnings, scan marks with distance, the focused thing ("[LMB] Open the vent grille") and the ability keys. Look input turns the machine's camera.
- **Direct view** (toggle key, or a port without screen, or a machine without camera): the player looks around for real, the controller still in hand (a box with a stick that tilts, a cable to the port). Move keys still drive the machine and left/right steers it like an RC car.
- **The body is exposed**: any damage to it yanks the cable (engine damage here, GAS health through RemoteOperationCombatBridge).

## Pieces

| Class | Where | What |
|---|---|---|
| `URemoteOperableComponent` | on the machine pawn | name, camera feed and its look, battery (drains while driven, abilities add to it, charges on its dock = where it was placed), radio range and wall loss, integrity (engine damage or `ApplyHit`), abilities. Interactable: plug into the machine itself (`bHasOwnPort`), recover it (back to its dock) when its battery died, repair it with an item of `RepairItemCategory`. |
| `URemoteOperatorComponent` | on the player pawn | plugging, input (works with no asset: default keys built at runtime), view switching, held controller, signal, feed drawing, body hits. |
| `URemoteLinkPortComponent` | on a terminal, wall box | the socket: cable end, radio source, list of machines (empty = all in range), allowed kinds, controller item required, power. |
| `ARemoteTerminal` | place in levels | console with a screen, a port and a camera framing the screen. Interact to plug in. |
| `URemoteRelayComponent` | on any actor | radio repeater: machines near it keep their signal. |
| `URemoteAccessComponent` | on levers, grilles, valves | what the Use ability can operate (fires `OnUsed`, can call the owner's interaction with the machine as interactor). |
| `ARemoteHeldController` | spawned | the controller in hand, engine shapes; make a Blueprint child for real meshes. |
| `URemoteAbility` + `RemoteAbilities.h` | in a machine's Abilities | Use, Grab (light or `Remote.Grabbable` objects), Lamp (lights tagged `RemoteLamp`), Scan (marks non-player pawns and `Remote.Scannable` actors on every feed), Lure (AI hearing noise, tag `RemoteLure`), Hop. Blueprint subclasses: On Pressed / On Released / On Tick. |
| `IRemoteMachineInterface` | optional, on the pawn | custom driving (RemoteMove / RemoteLook / RemoteJump / RemotePowerChanged). Without it: AddMovementInput, turning the pawn, pitching its feed camera, `ACharacter::Jump`. |

Any pawn can be a machine: an android is a character with a Remote Operable component (its AI brain is paused while driven).

## Default keys (while driving)

Move with the keys of Walk Action in Walk Mapping (the walking keys of the player; WASD / left stick when empty), look mouse / right stick (screen view only), C toggle screen/direct view, Tab next machine of the same port, E unplug. Abilities: Use LMB, Grab RMB, Lamp F, Scan R, Lure G, Hop Space (each ability has its own keys). Driving input sits at priority 50 over the pawn's own mappings and consumes these keys; other keys still reach the pawn.

## Signal

Best of the port and every powered relay: `sqrt(1 - distance / range)`, times `1 - WallLoss` per wall crossed (4 at most). At 0, static fills the screen; after `NoSignalGrace` seconds the link drops and the machine stays where it is (it can be linked again from closer, or fetched). A machine plugged by cable has a full signal up to `CableLength`, then the cable comes off.

## Events (gameplay event bus)

`Event.Remote.Linked`, `Unlinked` (Name = reason), `BodyHit`, `SignalLost`, `MachineLost` (battery dead away from home), `MachineDestroyed`, `MachineRecovered`, `Noise`, `Marked`, `Used`. The body carries the actor tag `Remote.Operating` while driving.

## Not yet

Saving machine states (they reset on load), hands animation on the controller, sounds (static, beeps, servo), a handheld screen.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/RemoteOperation`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** CableComponent, EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `URemoteAccessComponent` | Marks something a remote machine can use with its Use ability: a lever, a valve, a vent grille opened from inside, a small terminal. |
| `URemoteLinkPortComponent` | Where the held controller is plugged: a socket on a terminal, a wall box, a maintenance panel. |
| `URemoteOperableComponent` | Makes a pawn a remote-controlled machine: spider drone, cart, android, anything with a pawn. |
| `URemoteOperatorComponent` | On the player's pawn: lets them drive remote machines with a held controller plugged into a port. |
| `URemoteRelayComponent` | Radio relay (antenna, repeater box): machines near it keep their signal even far from the port. |

### Actors to place or subclass

| Class | |
|---|---|
| `ARemoteHeldController` | The controller in the player's hands while driving: a small box with a stick that tilts with the move input, a cable running to the port. |
| `ARemoteTerminal` | A console with a screen and a port: interact to plug the controller in and drive the machines of its port (Port > Machines). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URemoteOperationSubsystem` | Registry of the level's machines, ports and relays, radio signal maths and scan marks. |

### Interfaces to implement

| Class | |
|---|---|
| `IRemoteMachineInterface` | Optional, on a machine pawn that drives itself its own way (spider drone on walls, cart). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`RemoteOperation.Ability.Drop`, `RemoteOperation.Ability.Grab`, `RemoteOperation.Ability.Hop`, `RemoteOperation.Ability.Lamp`, `RemoteOperation.Ability.Lure`, `RemoteOperation.Ability.Scan`, `RemoteOperation.Ability.Use`, `RemoteOperation.Grab.Holding`, `RemoteOperation.Osd.BatteryLow`, `RemoteOperation.Osd.NoVideo`, `RemoteOperation.Osd.SignalLost`, `RemoteOperation.Osd.SignalWeak`, `RemoteOperation.Prompt.PlugMachine`, `RemoteOperation.Prompt.Recover`, `RemoteOperation.Prompt.Repair`, `RemoteOperation.Prompt.Wreck`, `RemoteOperation.Scan.Found`, `RemoteOperation.Scan.Nothing`, `RemoteOperation.Terminal.Name`, `RemoteOperation.Terminal.NeedController`, `RemoteOperation.Terminal.NoMachine`, `RemoteOperation.Terminal.NoPower`, `RemoteOperation.Terminal.Plug`, `RemoteOperation.Why.NoController`, `RemoteOperation.Why.NoMachine`, `RemoteOperation.Why.NoPower`, `RemoteOperation.Why.Unavailable`

### Gameplay tags it defines

`Event.Remote`, `Event.Remote.BodyHit`, `Event.Remote.Linked`, `Event.Remote.MachineDestroyed`, `Event.Remote.MachineLost`, `Event.Remote.MachineRecovered`, `Event.Remote.Marked`, `Event.Remote.Noise`, `Event.Remote.SignalLost`, `Event.Remote.Unlinked`, `Event.Remote.Used`, `Item.Tool.RemoteController`

### Console commands

`remote.battery`, `remote.damage`, `remote.link`, `remote.list`, `remote.recover`, `remote.unlink`, `remote.view`

<!-- END GENERATED -->
