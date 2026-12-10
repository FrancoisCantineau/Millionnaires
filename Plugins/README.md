# Plugins

Every gameplay feature of Millionnaires lives in a plugin and can be removed by disabling that plugin.
Every plugin outside the "specific to this game" table is meant to be dropped into another Unreal
project (another genre too: roguelike, survival, shooter) as is.

## Reusing a plugin in another project

1. Open the plugin's own `README.md`: its **Copy into another project** line lists the plugin folders
   to copy (the plugin and the base plugins it needs), and the engine plugins to enable.
2. Copy those folders into the other project's `Plugins/`, enable them (`.uproject` or Edit > Plugins),
   regenerate the project files and build.
3. Gameplay tags are native (`UE_DEFINE_GAMEPLAY_TAG`): nothing to import. Optional tags a plugin
   reads from config are listed in its README.
4. Settings are in Project Settings (pages listed in each README). Nothing points to `/Game/...`
   in C++: assets are chosen in settings or on the components.
5. Player-facing texts are English by default. Change the wording or write them in your language,
   without a localization pass, in **Project Settings > Game > Game Texts** (keys in each README).
   Millionnaires' French wording is in `Config/DefaultGame.ini`, section `GameTextSettings`.
6. Two plugins talk only through a **bridge** plugin or through **event bus tags by name** (soft links:
   harmless when the other plugin is absent). Copy a bridge only if you copy both sides.

Keeping it that way (run before a PR, no Unreal needed):
- `python3 Tools/CodeChecks/check_all.py`: includes vs Build.cs, engine modules, exports, reflection.
- `python3 Tools/PluginDocs/generate_plugin_readmes.py`: rewrites the generated part of every plugin
  README from the code (`--check` only reports stale ones).

Rules:
- **Base plugins** (GameplayCore, ContextFramework, SaveFramework, the *Contracts* plugins, Consumables) depend on nothing of the game. Every other plugin may depend on them.
- **Feature plugins** depend on base plugins and, when one is built on another, on that lower feature (WeaponSystem on CombatCore, CreatureAI on EnemyAI, LootSystem on InventorySystem). Never on a plugin specific to this game, never on a bridge, never on the game module (`Tools/CodeChecks/check_layers.py` checks it).
- **Bridge plugins** (category `Gameplay|Bridges`) are the small glue between two feature plugins. Disable a bridge and the two features simply stop talking.
- Feature components are added to characters **in Blueprint**. The player pawn forwards its input to every component implementing `IInputReceiverInterface`, so a feature reacts to its own input tag without the player knowing it.
- Each plugin logs in its own category (`LogQuest`, `LogWeaponSystem`...).

## Base

| Plugin | Role |
|---|---|
| GameplayCore | Event bus, game clock, game texts (wording overrides), input receiver and action gate contracts, weighted random. |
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
| NeedsSystem | Needs on the game clock (stages, decay, modifiers, saved); hunger preset. | GameplayCore, SaveFramework |
| PlayerRecovery | No game over: during a mission take over the next crew member (body stays, can be carried to an infirmary), otherwise wake up at a recovery point. | GameplayCore |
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
| ServiceAutomata | Service robots and machines you ask for things (bartender, cleaner, porter, guide, room service, dispensers): requests and idle routines as lists of instanced steps in a profile, request buttons and call panels, spots and messes, power with battery and reboot, malfunctions (stutter, wrong or refused requests, noise the AI hears), saved. | GameplayCore, InteractionContracts, InventorySystem, Consumables, SaveFramework |
| Intercom | Two-way intercom: boxes in the rooms, calls ringing at consoles, physical buttons (answer, questions, hang up), rings again then missed, caller profiles as data. Impostor calls (a stolen voice) can only replay heard lines and have no breath on the line; rationed. Heard voices saved. | GameplayCore, InteractionContracts, SaveFramework |
| CrewMoments | Moments with the crew in a hub (shared meal, records, keepsakes given back, sleep): lower stress and play short scenes where the crew confides (codes, clues, knowledge). Crew comes from a provider interface. Saved. | GameplayCore, InteractionContracts, InventorySystem, SaveFramework |
| Onboarding | Teach the game without help screens: lessons as data (right moment, proof, hint ladder from a voice line to a blinking console to a discreet text), learned alone = never taught, scenario of the opening hour, hint mode setting (full, diegetic, off). Saved. | GameplayCore, SaveFramework |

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
| GameClockSaveBridge | Saves the game clock. |
| InventoryWeapons | Inventory and weapons: ammo items, weapons reload from the owner's inventories. |
| NeedsCombat | Needs and health: a need stage drains or restores health. |
| NeedsMovement | Needs and movement: a need stage slows down, sprinting drains needs faster. |
| RecoveryCombat | Player recovery and combat: death starts the black-out and revives at the recovery point. |
| OrchestratorShipBridge | Orchestrator actions for the ship: incidents, power, missions. |
| DispatchPlayerRecovery | Dispatch and player recovery: the next crew member taken over comes from the Dispatch crew. |
| DispatchInventoryBridge | Dispatch and inventory: items with a Dispatch Gear fragment equip crew members, Dispatch Supply items become control room stores, armory deposit / withdraw. |
| ZoneLootBridge | Zone resources and loot: containers draw their items from the zone's finite stocks (Zone Loot item fragment). |
| DispatchZoneBridge | Dispatch and zone resources: missions go to the most logical known zone that still has the resource, hauls deplete that zone, reported danger and lost crew raise a zone's danger. |
| ServiceShipWorldBridge | Service automata and the ship: power cuts in their zone cut their mains (battery, freeze, reboot). |
| ServiceZoneBridge | Service automata and zone resources: step Take Zone Resource (dispensers run dry with the zone), zone of a walking robot. |
| CrewRescueIntercomBridge | Crew rescue and intercom: lost crewmates call the control room from the nearest box; missed calls count until the crewmate is taken; their voices feed what impostors can replay. |
| CreatureIntercomBridge | Creatures and intercom: behaviour Fake Intercom Call (the Mimic calls with a stolen voice, then waits in ambush by the box). |
| DispatchCrewMoments | Dispatch and crew moments: the Dispatch crew, its stress, the control room stores and sleep (RestAgent) are the moments' crew. |
| OnboardingDialogueBridge | Onboarding and dialogue: onboarding lines on the radio (Comms), speakers mapped by id (MERIDIAN the ship AI, Mara). |
| OnboardingIntercomBridge | Onboarding and intercom: action Intercom Call (a crewmate calls the control room, answering it is the lesson). |
| OnboardingDeckMapBridge | Onboarding and deck maps: actions Map Route / Map Marker; map clicks published on the bus (Event.DeckMap.*). |
| OnboardingLightSenseBridge | Onboarding and light sense: condition Player In Darkness (the moment for the flashlight). |

## The game module

`Source/Millionnaires` only keeps what is specific to this game and glues plugins together: the player and enemy base classes, the player controller (input routing, dispatch and mission phases), the character definition and stats, the status attribute set, the ship screen actor, game consumable effects (health, battery) and debug commands.
