# ServiceAutomata

Service robots and machines the player can ask for things: a bartender pours a drink, a cleaning robot scrubs stains (blood included), a porter carries items to a locker, a guide leads the way and waits for you, room service walks to whoever called it, a coffee machine serves until its stock runs out. Without power they do nothing.

## How it works

- **`UServiceAutomatonComponent`** makes any actor an automaton. On a pawn with an AI controller it walks (NavMesh needed); on any other actor it is a machine that stays put. Ready-made: `AServiceAutomaton` (walking robot: character + status light + speech screen) and `AServiceDispenser` (machine).
- **`UServiceAutomatonProfile`** (data asset, one per kind): name, roles (`Service.Role.*`), **requests**, **idle routines**, voice lines, power and malfunction tuning.
- A request or a routine is a list of **steps** (instanced `UServiceTask`, run one after the other, each run on its own copy):
  `Move To` (spot, requester, home, player), `Lead To` (guide: waits when you fall behind), `Say`, `Wait` (sound, montage), `Give Item`, `Apply Consumable` (drink on the spot), `Transfer Items` (requester / automaton / stash spot, filtered by item categories), `Clean Mess`, `Make Noise` (AI hearing), `Publish Event` (open a door, teach a code with `Event.Knowledge.Learned`...), `Set Malfunction`. Subclass `UServiceTask` in C++ or Blueprint for more; bridges add their own (`Take Zone Resource`).
- **Asking:** use the automaton (it offers its first request marked *Offer On Body*), or a **`UServiceRequestButtonComponent`** (a box the player looks at: the bar's menu card, a wall **`AServiceCallPanel`**). A button targets a placed automaton, the automaton on its own actor, or the nearest powered one having a role. Scripts: `RequestService`, `UServiceSubsystem::SendCommand`, or the bus commands `Event.Service.Command.Request / Malfunction / Reboot` (roles in AdditionalTags, request id in Name).
- **Requests** have saved uses (*Max Uses*), a cooldown, refusal lines. One request at a time; a request interrupts an idle routine.
- **Spots** (`UServiceSpotComponent`, `AServiceSpot`): where automata go (counter, shelf, stash, patrol, destinations). **Messes** (`UServiceMessComponent`, `AServiceMess` decal): what cleaners remove; cleaned messes are saved.
- **Power:** `SetPowered` (script switch) and `SetMainsPower` (set by a power bridge). *Battery Seconds* keeps a robot going after a cut. Off = the job stops, it freezes where it stands, lights out (lights tagged `ServiceLight` on the actor), the request in progress is lost. Back on = reboot line after *Reboot Seconds*, with a chance to come back broken.
- **Malfunction:** stuttering lines and pitch, chance to refuse or to serve another request, malfunction routines instead of idle ones, flickering amber lights, a noise the AI hears every few seconds (`UAISense_Hearing`, tag `ServiceMalfunction`), `Event.Service.Malfunction` on the bus (add a tension rule for it in Atmosphere). Ends after a while, by `Reboot`, or by the command.
- **Speech:** `OnSpoke` (text, sound) for a subtitle widget; a text render tagged `ServiceSpeech` on the actor shows the line (a face screen).
- **Save:** uses left, malfunctions and cleaned messes (global record `ServiceAutomata`).
- **Console:** `service.list [name]`, `service.request <name|all> <RequestId>`, `service.malfunction <name|all> [seconds|off]`, `service.power <name|all> <on|off|mainson|mainsoff>`, `service.reset`.

## Bridges

- `ServiceShipWorldBridge`: power cuts of the ship cut the mains of the automata in their zone.
- `ServiceZoneBridge`: step *Take Zone Resource* (draw from the zone's finite stocks), and the zone a walking robot stands in.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ServiceAutomata`, `Plugins/SaveFramework`, `Plugins/Consumables`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UServiceAutomatonComponent` | Makes its owner a service automaton: a robot (a pawn with an AI controller: it walks) or a machine (any actor: it stays put). |
| `UServiceMessComponent` | Something a cleaning automaton removes: a stain, broken glass, a blood trail (a decal or a mesh actor with this component). |
| `UServiceRequestButtonComponent` | A physical button that asks an automaton for one request: a drink on the bar's menu card, "Room service" on a cabin's wall panel, "Clean" on a corridor call box. |
| `UServiceSpotComponent` | A place service automata go to: behind the counter, in front of the bottle shelf, a patrol point, a locker a porter fills (its owner's inventory), a destination a guide leads to. |

### Actors to place or subclass

| Class | |
|---|---|
| `AServiceAutomaton` | A walking service robot ready to place: a character driven by a plain AI controller (needs a NavMesh), with the automaton component, a status light and a small screen for its lines. |
| `AServiceCallPanel` | A wall call panel (room service, cleaning, a guide): a mesh and one request button. |
| `AServiceDispenser` | A machine that serves without moving: water fountain, coffee machine, snack or drug dispenser, a bartender arm fixed behind the counter. |
| `AServiceMess` | A ready-made mess: a decal (set its material) with a mess component. |
| `AServiceSpot` | A spot placed on its own. |

### Data assets to create

| Class | |
|---|---|
| `UServiceAutomatonProfile` | What a kind of service automaton is and does: its requests, its idle routines, its voice, how it malfunctions. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UServiceSaveSubsystem` | Remembers the automata (uses left, malfunctions) and the cleaned messes. |
| `UServiceSubsystem` | Every service automaton, spot and mess of the level, and the bus commands (Event.Service.Command.*). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Service.Button.NoAnswer`, `Service.Button.Unavailable`, `Service.DefaultName`, `Service.Line.Busy`, `Service.Line.Empty`, `Service.Prompt.Ask`, `Service.Prompt.Busy`, `Service.Prompt.Off`, `Service.Prompt.Rebooting`, `Service.Prompt.Talk`, `Service.Reason.Busy`, `Service.Reason.Cooldown`, `Service.Reason.Empty`, `Service.Reason.Off`, `Service.Reason.Rebooting`, `Service.Reason.Unknown`

### Gameplay tags it defines

`Event.Service.Command`, `Event.Service.Command.Malfunction`, `Event.Service.Command.Reboot`, `Event.Service.Command.Request`, `Event.Service.Malfunction`, `Event.Service.MalfunctionEnded`, `Event.Service.MessCleaned`, `Event.Service.PoweredDown`, `Event.Service.PoweredUp`, `Event.Service.RequestCompleted`, `Event.Service.RequestRefused`, `Event.Service.RequestStarted`, `Service.Role`, `Service.Role.Bartender`, `Service.Role.Cleaner`, `Service.Role.Dispenser`, `Service.Role.Guide`, `Service.Role.Medic`, `Service.Role.Musician`, `Service.Role.Porter`, `Service.Role.Steward`, `Service.Spot`, `Service.Spot.Charger`, `Service.Spot.Counter`, `Service.Spot.Destination`, `Service.Spot.Patrol`, `Service.Spot.Shelf`, `Service.Spot.Stash`

### Console commands

`service.list`, `service.malfunction`, `service.power`, `service.request`, `service.reset`

<!-- END GENERATED -->
