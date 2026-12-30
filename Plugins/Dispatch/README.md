# Dispatch

Send a crew on missions from a control room. Game-agnostic: a ship, a bunker, a roguelike camp.

## Architecture

```
UDispatchSubsystem (game instance, ticks, saved as "Dispatch")
 ├─ crew        FDispatchAgentState per member: status, health, stress, fatigue, conditions, skill XP, loadout
 ├─ stores      resources (tags, eaten every day by UpkeepRules) + armory items (gear with condition)
 ├─ offers      generated from UDispatchMissionDefinition, weighted up when the stores run low
 ├─ missions    Accepted -> Traveling -> Working -> Returning -> Completed / Failed
 │               events rolled per stage (UDispatchMissionEvent + effects), outcome rolled at end of work
 ├─ radio log   lines from UDispatchRadioLines ({Agent} {Zone} {Resource} {Amount}), published on the event bus
 └─ services    UDispatchZoneService (where / what the world holds), UDispatchLoadoutService (what gear is worth)

Control room (view only): ADispatchPlayerController + UDispatchMissionManagerComponent, camera, cursor,
map sites (ADispatchMissionSiteActor, optional ZoneTag), widgets. UDispatchAgentComponent = a crew
member's body in the control room (hidden while away).
```

Without bridges the Dispatch works alone: missions go to their `targetZone`, resources are infinite,
gear comes from `UDispatchGearDefinition` assets.

## Bridges

| Bridge | Adds |
|---|---|
| DispatchZoneBridge | Missions target the best **known** zone that still has the resource (ZoneResources), hauls deplete it, reported danger and lost crew raise zone danger, zone stocks regenerate with Dispatch days. |
| DispatchInventoryBridge | Item fragments *Dispatch Gear* (weapons equip crew) and *Dispatch Supply* (rations become stores), armory deposit / withdraw for Blueprints. |
| DispatchPlayerRecovery | Player Recovery takes the next relay member from the crew; downed = Missing until the body reaches the infirmary. Off by default until PlayerRecovery is merged. |

## Data

- **Mission definition**: legacy fields (title, success model, difficulty bars, durations) + type, target zone or `haulResource` with a zone preference, rewards, events (instanced), stress / fatigue, offer weight, min day, repeatable, requestable.
- **Event**: stages, base chance + difficulty bar + zone danger - best skill - team firepower (combat), zone / agent trait conditions, target (random, weakest, most skilled, whole team), effects, radio lines.
- **Effects**: Damage, Stress, Delay, Success modifier, Find, Wear gear, Turn back, Lose agent, Zone danger, Discover zone, Recruit survivor, Publish gameplay event, Blueprint.
- **Agent profile**: skills, role, biography, traits, carry capacity, toughness, composure, loadout slots, starting loadout, playable pawn class, in crew at start.
- **Project Settings > Game > Dispatch**: content lists, time scale, offer spawning, success weights, crew recovery, upkeep, events on the bus, recruit event tags.

Starting content: `py dispatch_content.py` in the editor console (Content/Python), settings already in `Config/DefaultGame.ini`.

## Events published (GameplayCore bus)

`Event.Dispatch.Offer.Added`, `Event.Dispatch.Mission.Accepted / Completed / Failed`,
`Event.Dispatch.Agent.Injured / Missing / Dead / Returned / Recruited / Found`, `Event.Dispatch.Supply.Low / Out`.
Instigator = the agent's body when known; AdditionalTags = zone and resource.

Listened: `RecruitEventTags` (default `Event.Crew.Arrived`, payload = UDispatchAgentProfile).

## Console (non-shipping)

`dispatch.status`, `dispatch.offer Resource.Food`, `dispatch.send [n]`, `dispatch.recall`, `dispatch.skip <s>`,
`dispatch.day`, `dispatch.stock Resource.Food 5`, `dispatch.heal`, `dispatch.newrun`, `dispatch.pause`, `dispatch.resume`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Dispatch`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UDispatchAgentComponent` | The body of a crew member in the control room. |
| `UDispatchCameraManagerComponent` | Component that keeps track of available DispatchCameraSpot instances and handles camera cycling. |
| `UDispatchCursorComponent` | Cursor component responsibilities: - trace under cursor - compute hover state - compute a "hold" radial progress (0..1) when hovering APawn or actors tagged HoverableTag - optional slow motion while hovering character... |
| `UDispatchMissionManagerComponent` | The control room's handle on the Dispatch. |
| `UDispatchMissionOfferClickProxyComponent` | Attach to any actor you want to be clickable for mission UI. |
| `UDispatchMissionWorldIndicatorComponent` | World indicator driver for the Dispatch phase. |
| `UDispatchUIManagerComponent` | UI manager component for Dispatch mode. |

### Actors to place or subclass

| Class | |
|---|---|
| `ADispatchCameraSpot` | Simple camera spot the DispatchPlayerController can blend to when cycling cameras. |
| `ADispatchGameMode` | GameMode for the Dispatch control room. |
| `ADispatchMissionNotificationPoint` | Notification point placed in the map. |
| `ADispatchMissionOfferIndicatorActor` | World-space actor spawned for each mission offer. |
| `ADispatchMissionSiteActor` | Mission site actor placed in the level. |
| `ADispatchPlayerController` | Dispatch PlayerController. |

### Data assets to create

| Class | |
|---|---|
| `UDispatchAgentProfile` | What the Dispatch needs to know about an agent it can send on missions: identity for the UI and the numbers used by the success chance. |
| `UDispatchGearDefinition` | A piece of gear that only exists for the Dispatch (no inventory item behind it). |
| `UDispatchMissionDefinition` | Mission Definition: defines what a mission is, how it spawns, where it can spawn, and how long it stays available before expiring. |
| `UDispatchRadioLines` | What the crew says on the radio at each step of a mission. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchSubsystem` | The Dispatch itself: the crew, the control room stockpile, the offers and the missions running out there. |

### Interfaces to implement

| Class | |
|---|---|
| `IDispatchInteractableInterface` | Interface used by any actor that should react to hover and click events in the Dispatch room. |

### Widgets

| Class | |
|---|---|
| `UDispatchCursorRadialWidget` | Base widget used by Dispatch UI to display a radial progress at the mouse position. |
| `UDispatchFadableWidget` | Base UMG widget with built-in fade in/out: - RequestVisible(true) -> fades to opacity 1 and becomes visible - RequestVisible(false) -> fades to opacity 0 then becomes hidden No UMG animation setup required. |

### Project Settings pages

| Class | |
|---|---|
| `UDispatchSettings` | Project Settings > Game > Dispatch. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Dispatch.Chance.Complication`, `Dispatch.Chance.Loot`, `Dispatch.Chance.Monster`, `Dispatch.ControlRoom`, `Dispatch.Mission`, `Dispatch.Radio.SpokenLine`, `Dispatch.TermAffinity`, `Dispatch.TermBase`, `Dispatch.TermCondition`, `Dispatch.TermDanger`, `Dispatch.TermDifficulty`, `Dispatch.TermGear`, `Dispatch.TermSkills`, `Dispatch.TermTeam`, `Dispatch.Why.Dead`, `Dispatch.Why.Duplicate`, `Dispatch.Why.Missing`, `Dispatch.Why.NoMissionFor`, `Dispatch.Why.NoResource`, `Dispatch.Why.NoZone`, `Dispatch.Why.NoZoneWith`, `Dispatch.Why.NotRecruited`, `Dispatch.Why.NothingToScout`, `Dispatch.Why.OfferGone`, `Dispatch.Why.OnMission`, `Dispatch.Why.Recovering`, `Dispatch.Why.Resting`, `Dispatch.Why.TeamSize`, `Dispatch.Why.TooStressed`, `Dispatch.Why.TooWounded`, `Dispatch.Why.UnknownAgent`

### Gameplay tags it defines

`Dispatch.Condition.Shaken`, `Dispatch.Condition.Wounded`, `Dispatch.Gear.Armor`, `Dispatch.Gear.Tool`, `Dispatch.Gear.Weapon`, `Dispatch.Log.Alert`, `Dispatch.Log.Radio`, `Dispatch.Log.Report`, `Dispatch.Log.System`, `Dispatch.Mission.Explore`, `Dispatch.Mission.Repair`, `Dispatch.Mission.Rescue`, `Dispatch.Mission.Scavenge`, `Event.Dispatch.Agent.Dead`, `Event.Dispatch.Agent.Fled`, `Event.Dispatch.Agent.Found`, `Event.Dispatch.Agent.Injured`, `Event.Dispatch.Agent.Missing`, `Event.Dispatch.Agent.Panicked`, `Event.Dispatch.Agent.Recruited`, `Event.Dispatch.Agent.Resting`, `Event.Dispatch.Agent.Returned`, `Event.Dispatch.Mission.Accepted`, `Event.Dispatch.Mission.Completed`, `Event.Dispatch.Mission.Failed`, `Event.Dispatch.Offer.Added`, `Event.Dispatch.Supply.Deposited`, `Event.Dispatch.Supply.Low`, `Event.Dispatch.Supply.Out`, `Resource.Food`, `Resource.Medical`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.Arrived`, `Event.Crew.Taken`

### Console commands

`dispatch.day`, `dispatch.heal`, `dispatch.newrun`, `dispatch.offer`, `dispatch.pause`, `dispatch.recall`, `dispatch.resume`, `dispatch.send`, `dispatch.skip`, `dispatch.status`, `dispatch.stock`

<!-- END GENERATED -->
