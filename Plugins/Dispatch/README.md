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
