# Passages

Ways through a building or a ship besides corridors, each one with a decision attached:

| Actor | What it brings |
|---|---|
| `APassageElevator` | Elevators, closed or **glass** (build the cabin under `Cabin`, the shaft or an open rail along a window around it). Landing buttons, cabin panel, optional shuttle mode. Without power a moving cabin can **get stuck between floors** (jolt, emergency hatch in the roof), then resumes when power returns. The arrival bell can be heard by creatures. |
| `APassageBulkhead` | Heavy bulkhead door that **seals a section on an alert** (klaxon, slow descent you can dive under, waits for a clear doorway), forcing a detour. Manual crank on both sides: slow, loud, the leaf drops back if you walk away. Remote override from a control panel. **Use few of them**: each one should be an event. |
| `APassageChute` | One-way chute (rubbish, laundry, cargo): slide down a spline several floors, look around but not steer, land loudly. To flee, or a shortcut from the top of a section to its bottom. Lockable. |
| `APassageHatch` | Vent grille, duct cover, floor or ceiling hatch. Front (room side) and back (duct side) each have their own access: open, **kick out** (loud, cover flies off), locked (an AccessControl lock: **unscrew with a screwdriver**), none. Opened for good and saved: it becomes a shortcut. |
| `APassageCrawlVolume` + `UPassageCrawlComponent` | Ducts and crawl spaces: low capsule, slow, cannot stand, jump or do blocked actions; muffled metal knocks heard by creatures. Works with the normal crouch, no animation needed. |

All of them are `APassageBase`: an id (saves, deck map links), a link tag (shortcuts), a zone and a
floor (power cuts, sealing), handles (`UPassageHandleComponent`) the player looks at and uses.
`UPassageSubsystem` remembers what was opened (SaveFramework record "Passages") and holds the seal
orders. Nothing here knows the power system, the shortcuts, the maps or the creatures: bridges do.

## Bridges in this project

- **PassagesShipWorldBridge**: power cuts stop elevators and motorised bulkheads; fires (Project
  Settings > Passages Ship World Bridge) and incidents with `Incident.AffectsSystem.Bulkhead` seal
  their zone's bulkheads until resolved.
- **PassagesShortcutsBridge**: a hatch or chute with a Link Tag unlocks that shortcut when it opens,
  and opens when the shortcut is unlocked elsewhere.
- **DeckMapPassagesBridge**: a passage whose Passage Id is a plan link id opens (hatch, chute) or
  blocks (bulkhead, elevator) that link on the deck maps.
- **PassagesCreatureBridge**: creature behaviour *Travel Through Vents*: in at one vent, knocking
  through the ducts, out of a vent near the player, ripping shut grilles out.

## Setting up (editor)

- **Player**: add `UPassageCrawlComponent`. Its capsule radius must be at most `CrawlHalfHeight`.
  Until crawl animations exist, set `MeshDrop` (about 40) so the head camera sits inside the duct.
- **Duct**: walls and floor of about 80 x 80 cm, a `APassageCrawlVolume` along it sticking out
  ~50 cm past each mouth, an `APassageHatch` at each mouth (+X toward the room). For creatures:
  same `VentNetwork` on the hatches of one network, `RoomSidePoint` where a creature can stand.
- **Grille unscrewed from the room**: on the hatch, add an AccessControl lock component, Force Tool
  Category `Item.Tool.Screwdriver`, Force Seconds 4, Force Noise Loudness 0.3, Lock Name "Grille".
- **Elevator**: Stops from the lowest to the highest (Height, name, landing door). Landing doors:
  any door with Open / Close functions (AShipDoor with Auto Open off) or `IPassageDoorInterface`.
  Add `UPassageHandleComponent` buttons: "Call" + Index beside each landing door, "Go" + Index on
  the cabin panel (under `Cabin`), "Hatch" in the cabin roof.
- **Glass elevator**: same actor, glass cabin meshes under `Cabin`, Speed 100 to 150, the shaft
  open on a window (the view is the point). A cut between two floors with the planet below is the
  moment it is built for.
- **Bulkhead**: place the leaf open; `LeafClosedOffset` is its travel; size `Blocker` and
  `Doorway` to the opening; move the two cranks onto the walls.
- **Chute**: draw `Path` from the hatch to the exit, a capsule half-height above the chute floor.

Console: `passage.list`, `passage.seal [Zone] [Floor]`, `passage.unseal`, `passage.open <Id|Tag>`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Passages`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UPassageCrawlComponent` | Lets a character crawl through ducts and crawl spaces (APassageCrawlVolume). |
| `UPassageHandleComponent` | An invisible box the player looks at and uses on a passage: an elevator button, a bulkhead crank, one side of a grille. |

### Actors to place or subclass

| Class | |
|---|---|
| `APassageBase` | Base of every passage actor (elevator, bulkhead, chute, hatch). |
| `APassageBulkhead` | A heavy bulkhead door that seals a section when something goes wrong (fire, breach, alert), forcing a detour. |
| `APassageChute` | A one-way chute (rubbish chute, laundry chute, cargo slide): the player opens the hatch, drops in and slides down the Path spline to its end, several floors below, then tumbles out loudly. |
| `APassageCrawlVolume` | A duct or crawl space: characters with a UPassageCrawlComponent crawl while inside. |
| `APassageElevator` | An elevator between floors: a cabin riding in a shaft, buttons, landing doors. |
| `APassageHatch` | A vent grille, a duct cover, a floor or ceiling hatch: the mouth of a crawl space or a service shaft. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPassageSubsystem` | The memory and the switchboard of passages, for the whole game. |

### Interfaces to implement

| Class | |
|---|---|
| `IPassageDoorInterface` | A door that a passage drives (the landing doors of an elevator). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Bulkhead.DefaultName`, `Bulkhead.Prompt.Crank`, `Bulkhead.Prompt.Cranking`, `Bulkhead.Prompt.Sealed`, `Chute.DefaultName`, `Chute.Prompt.Enter`, `Elevator.DefaultName`, `Elevator.Prompt.Call`, `Elevator.Prompt.Go`, `Elevator.Prompt.Hatch`, `Elevator.Prompt.Here`, `Elevator.Prompt.NoPower`, `Elevator.Prompt.Open`, `Elevator.Prompt.OutOfService`, `Elevator.Prompt.Stuck`, `Elevator.StopName`, `Hatch.DefaultName`, `Hatch.Prompt.Close`, `Hatch.Prompt.Kick`, `Hatch.Prompt.Locked`, `Hatch.Prompt.Open`, `Passages.DefaultName`

### Gameplay tags it defines

`Event.Passage.Cranking`, `Event.Passage.Crawl.Entered`, `Event.Passage.Crawl.Exited`, `Event.Passage.OpenRequested`, `Event.Passage.Opened`, `Event.Passage.Ride.Finished`, `Event.Passage.Ride.Started`, `Event.Passage.Sealed`, `Event.Passage.Stuck`, `Event.Passage.Unsealed`, `Item.Tool.Screwdriver`, `Passage.Seal.Manual`

### Console commands

`passage.list`, `passage.open`, `passage.seal`, `passage.unseal`

<!-- END GENERATED -->
