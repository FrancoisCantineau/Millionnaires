# Metro

Metro lines on splines, and a whole metro **network** above them, shared by every level and saved.

## Lines (as before)

`UMetroLineComponent` on the actor holding the line's spline, `AMetroStation` actors attached under it
(they snap to the spline), a head train with `USplineFollowerComponent` (accelerate, cruise, brake into
stations, doors, dwell) and trailing `AMetroWagon`s. `HoldLine(Reason)` stops a line (a train mid-track
brakes where it is and opens its doors). Without a network, nothing else changes.

## Network

Project Settings > Game > Metro > Network = a `UMetroNetworkDefinition` (stations, lines, tracks between
two stations, trains). Placed actors name their entry: `LineId` on the line component, `StationId` on each
station, `TrainId` on each train head. `UMetroNetworkSubsystem` (game instance, save record "Metro"):

- **Stations**: Open, Dormant (never restarted: `bStartsDormant`, restarted at its console, saved), Dark
  (no power, given by a bridge), Closed (`CloseStation(Id, Reason)`). Trains run through a station that is
  not open, unless the track after it is closed: then they stop there anyway (forced terminus).
- **Tracks**: Locked (`BranchTag` not unlocked yet; `UnlockBranch`, `Event.Metro.UnlockRequested` or any
  event of the settings' Unlock Event Tags, saved), Damaged (until repaired, saved), Cut (one or more
  reasons, lifted one by one). A train never leaves a station towards a closed track: it waits there.
- **Trains**: break down by themselves (chance per game hour x settings multiplier, `UGameClockSubsystem`);
  a loaded train stops dead in the tunnel, doors open. Repaired on site with a `UMetroServicePanelComponent`
  (role Train Repair) on the train: takes `TrainRepairSeconds`, pauses if the repairer walks away, bangs
  loudly (AI hearing). Or `RepairTrain` / `Event.Metro.RepairRequested`.
- **Routes**: `FindRoute(From, To)` over open tracks (ride minutes), `FindStationForZone`.
- **Announcements**: `Announce(...)`; automatic ones for every change, arrivals on the platform.
  `UMetroAnnouncerComponent`s on a station play chime + voice while it has power; the station's
  `OnAnnouncementHeard` event feeds boards. `AnnouncementMirrorTag` republishes voiced ones for a game's own speakers.
- **Consoles**: `UMetroServicePanelComponent` (role Station Console) on a station console: restarts a
  dormant station (needs power), otherwise prints the station and its tracks (`OnPanelMessage`).

Blueprint events: station `OnNetworkStateChanged`, `OnAnnouncementHeard`; train `OnBrokenDownChanged`,
`OnPassedStation`, `OnEmergencyStop/Resume`. Bus events: see `MetroTags.h`. Console: `metro.list`,
`metro.restore <Station>`, `metro.power <Station> <0|1>`, `metro.cut / metro.uncut [Track]`,
`metro.damage <Track>`, `metro.repair <Train|Track>`, `metro.break <Train> [Track]`, `metro.unlock <Tag>`,
`metro.route <From> <To>`, `metro.announce <text>`.

## Game texts (English defaults, override in Project Settings > Game Texts)

`Metro.Announce.StationRestored` ({Station}), `.StationDark` ({Station}), `.SegmentClosed`, `.SegmentOpened`,
`.SegmentDamaged`, `.BranchUnlocked` ({A}, {B}), `.TrainBroken` ({Train}, {A}, {B}), `.TrainRepaired` ({Train}),
`.Arrival` ({Line}, {Station}); `Metro.Restore.Unknown`, `.Already`, `.NoPower`; `Metro.Prompt.Restore`,
`.Console`, `.Repair` ({0} = percent), `.StopRepair`; `Metro.Console.Restored` ({0}), `.Open`, `.Dark`,
`.Closed`, `.Dormant`, `.TrackOpen`, `.TrackLocked`, `.TrackDamaged`, `.TrackCut`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Metro`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UMetroAnnouncerComponent` | A platform speaker. |
| `UMetroLineComponent` | Placed on the same Actor as a metro line's spline (the "SplineOwner" trains reference). |
| `UMetroServicePanelComponent` | An invisible box the player uses on a station console or on a train's service hatch. |
| `USplineFollowerComponent` | Moves its owning Actor along a spline, handling acceleration, braking into stations, and dwell time. |

### Actors to place or subclass

| Class | |
|---|---|
| `AMetroStation` | A placeable stop point for a metro/train line. |
| `AMetroWagon` | A trailing wagon for a metro/train. |

### Data assets to create

| Class | |
|---|---|
| `UMetroNetworkDefinition` | A whole metro network as data: stations, lines, the tracks between stations, trains. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UMetroNetworkSubsystem` | The metro NETWORK of the whole game, above the placed lines (lives on the game instance, saved). |

### Project Settings pages

| Class | |
|---|---|
| `UMetroSettings` | Project Settings > Game > Metro. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Metro.Console.Closed`, `Metro.Console.Dark`, `Metro.Console.Dormant`, `Metro.Console.Open`, `Metro.Console.Restored`, `Metro.Console.TrackCut`, `Metro.Console.TrackDamaged`, `Metro.Console.TrackLocked`, `Metro.Console.TrackOpen`, `Metro.Prompt.Console`, `Metro.Prompt.Repair`, `Metro.Prompt.Restore`, `Metro.Prompt.StopRepair`, `Metro.Restore.Already`, `Metro.Restore.NoPower`, `Metro.Restore.Unknown`

### Gameplay tags it defines

`Event.Metro.Announcement`, `Event.Metro.Branch.Unlocked`, `Event.Metro.RepairRequested`, `Event.Metro.RestoreRequested`, `Event.Metro.Segment.Changed`, `Event.Metro.Station.Changed`, `Event.Metro.Station.Restored`, `Event.Metro.Train.Arrived`, `Event.Metro.Train.BrokenDown`, `Event.Metro.Train.EmergencyStop`, `Event.Metro.Train.Repaired`, `Event.Metro.Train.Resumed`, `Event.Metro.UnlockRequested`, `Metro.Announcement.Arrival`, `Metro.Announcement.Incident`, `Metro.Announcement.Service`

### Console commands

`metro.announce`, `metro.break`, `metro.cut`, `metro.damage`, `metro.list`, `metro.power`, `metro.repair`, `metro.restore`, `metro.route`, `metro.uncut`, `metro.unlock`

<!-- END GENERATED -->
