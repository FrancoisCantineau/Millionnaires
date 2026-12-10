# Plugins

Every gameplay feature of Millionnaires lives in a plugin and can be removed by disabling that plugin.

Rules:
- **Base plugins** (GameplayCore, ContextFramework, SaveFramework, the *Contracts* plugins, Consumables) depend on nothing of the game. Every other plugin may depend on them.
- **Feature plugins** depend only on base plugins. They never know each other.
- **Bridge plugins** (category `Gameplay|Bridges`) are the small glue between two feature plugins. Disable a bridge and the two features simply stop talking.
- Feature components are added to characters **in Blueprint**. The player pawn forwards its input to every component implementing `IInputReceiverInterface`, so a feature reacts to its own input tag without the player knowing it.
- Each plugin logs in its own category (`LogQuest`, `LogWeaponSystem`...).

## Base

| Plugin | Role |
|---|---|
| GameplayCore | Event bus, input receiver and action gate contracts, weighted random. |
| ContextFramework | Context stack per character: input mapping and receiver, camera, blocked actions, state tags. |
| SaveFramework | Game-agnostic save and persistence. |
| InteractionContracts | `IInteractionInterface`: what can be interacted with. |
| CharacterContracts | `ICharacterInterface`: state tags on characters. |
| Consumables | Consumable effects (heal, feed, recharge) and their context. |
| LightSense | How much light reaches a point (lux), measured from the level's light components, with occlusion traces. Component with lit/dark hysteresis. |

## Features (reusable in other games)

| Plugin | Role | Depends on |
|---|---|---|
| CombatCore | GAS health and damage, damage helpers, death handler, ability list, character GAS setup. | GameplayAbilities |
| WeaponSystem | Data-driven weapons: attack modes, executors, ammo and heat, durability, buffs, projectiles, weapons manager. | CombatCore |
| EnemyAI | One AI controller with sight and hearing, behavior tree nodes, look-at, disappear, camera-frustum visibility, teleport task, player noise emitter. | CombatCore |
| CreatureAI | Creatures driven by a brain of scored behaviours set in a data asset (archetype): frozen in light, hide when seen and reappear behind, flank, watch, lure, hunt, attack. Shadow spot finder, threat director (aggression, reveal and attack tokens, rare signature creature). | EnemyAI, LightSense, GameplayCore, CombatCore |
| InventorySystem | Slots, stacking, restricted pockets, item definitions with fragments, containers, save contract. | none |
| InteractionSystem | Focus trace, interact input, prompt widget. | GameplayCore, InteractionContracts |
| TraversalSystem | Ladders, gaps, ducts on top of contexts. | ContextFramework, InteractionContracts |
| MovementSpeedSystem | Speed profiles and modifiers for player and AI, hold-to-run. | GameplayCore |
| Flashlight | Battery flashlight with toggle input. | GameplayCore |
| CameraFeel | Head bob, breathing, sprint FOV. | none |
| NeedsSystem | Hunger. | none |
| InputChallenge | Quick-time challenges (spam, hold, sequence). | GameplayCore, InputGlyphCore |
| InputGlyphCore | Key and action icons. | none |
| QuestSystem | Quests and objectives, driven by the event bus. | GameplayCore |
| DialogueSystem | Linear and branching dialogues, subtitles, voice lines. | none |
| GameplayOrchestrator | Data-driven scripting on the event bus. | GameplayCore |
| DayNightCycleSystem | Day/night widget on DaySequence. | DaySequence |
| Metro | Spline metro lines: stations, head train (accel, brake, dwell), chained wagons, arrival ETAs, hold/release. | none |
| LightAwareness | Third-party (MIT) light detection. | none |
| Atmosphere | Fear: tension with build-up / peak / relax pacing fed by bus events, threats and darkness; ambience zones with tension-driven layers; scares placed around the listener; screen feedback. | GameplayCore |
| LootSystem | Loot tables, searchable containers (noise, lock, saved contents), zone provider contract, searchable bodies. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| AccessControl | Locks: hierarchical keys, learned codes, noisy forcing with a tool, remote unlock. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ShopSystem | Currency as items (wallet), catalogs, glass display kiosk with a robotic arm and a hatch, selling valuables. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ZoneResources | Zones (`Zone.*` tags) with finite resource stocks shared by every system that takes from the world, zone volumes, "nearest zone that still has X" queries. | SaveFramework |
| DeckMap | Stylised 3D map, floor by floor: rooms as extruded shapes on stacked decks pulled apart, links, route finding, live markers / zone states / route targets pushed by bridges (UDeckMapSubsystem), `UDeckMapTargetComponent` for any actor, UMG widget (orbit, zoom, deck focus, click, detail maps) and a ready-made screen widget. Maps imported from the plan editor's JSON. | GameplayCore (input contract) |
| Dispatch | Send a crew on missions from a control room: roster (health, stress, fatigue, skills, gear), stores eaten every day, offers driven by needs, missions in stages with data-driven events and radio log, saved. The top-down control room (camera, cursor, map, UI) is a view on top. Works alone (fixed zones, infinite resources) or with bridges. | GameplayCore, SaveFramework |

## Features specific to this game

| Plugin | Role | Depends on |
|---|---|---|
| ShipWorld | The ship: rooms, lights, broadcast, incidents, world state save. | SaveFramework |
| ShipMission | A mission run with the ship clock and escalation cues. | GameplayCore |
| ShipShortcuts | Shortcuts unlocked once and saved. | SaveFramework |
| CrewRescue | Lost crewmates to hire: rescue sites in locked rooms, hidden keys, distress calls, requirements, return to the control room. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ShipLife | Living ship: data-driven small events at hand-placed markers filtered by ship state; readable documents and audio logs. | GameplayCore, InteractionContracts, SaveFramework |

## Bridges

| Plugin | Connects |
|---|---|
| ItemSystem | Inventory and interaction: pickups in the world. |
| InventoryConsumables | Inventory and consumables: use an item from a slot. |
| FlashlightConsumables | Flashlight and consumables: a battery recharges the flashlight. |
| NeedsConsumables | Needs and consumables: food restores satiety. |
| MissionShipWorldBridge | Mission cues and the ship (speakers, power cuts). |
| AtmosphereShipWorldBridge | Atmosphere and the ship: lamps sputter / black out / cascade on scares, darkness feeds tension, intercom voices on speakers. |
| CreatureShipWorldBridge | Creatures and the ship: territories hit by a light incident (power cut) wake their creatures and raise aggression. |
| MetroShipWorldBridge | Metro and the ship: lines held during transit incidents (power cuts) in their zone. |
| DeckMapShipWorldBridge | Deck maps and the ship: power cuts darken their zone, other incidents pulse red. |
| DeckMapShipMissionBridge | Deck maps and missions: pending objectives as markers, route to the nearest one, then to the return area. |
| DispatchDeckMapBridge | Dispatch and deck maps: offers, teams out and missing crew on their zone; clicking one opens its Dispatch details. |
| OrchestratorQuestBridge | Orchestrator actions Start / Stop Quest. |
| OrchestratorDialogueBridge | Orchestrator action Start Dialogue. |
| OrchestratorSaveBridge | Saves the orchestrator world state. |
| QuestSaveBridge | Saves the quests. |
| DispatchInventoryBridge | Dispatch and inventory: items with a Dispatch Gear fragment equip crew members, Dispatch Supply items become control room stores, armory deposit / withdraw. |
| ZoneLootBridge | Zone resources and loot: containers draw their items from the zone's finite stocks (Zone Loot item fragment). |
| DispatchZoneBridge | Dispatch and zone resources: missions go to the most logical known zone that still has the resource, hauls deplete that zone, reported danger and lost crew raise a zone's danger. |

## The game module

`Source/Millionnaires` only keeps what is specific to this game and glues plugins together: the player and enemy base classes, the player controller (input routing, dispatch and mission phases), the character definition and stats, the status attribute set, the ship screen actor, game consumable effects (health, battery) and debug commands.
