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
   Several languages: add the GameLocalization plugin.
6. Two plugins talk only through a **bridge** plugin or through **event bus tags by name** (soft links:
   harmless when the other plugin is absent). Copy a bridge only if you copy both sides.

Keeping it that way (run before a PR, no Unreal needed):
- `python3 Tools/CodeChecks/check_all.py`: includes vs Build.cs, engine modules, exports, reflection.
- `python3 Tools/PluginDocs/generate_plugin_readmes.py`: rewrites the generated part of every plugin
  README from the code (`--check` only reports stale ones).

Rules:
- **Base plugins** (GameplayCore, ContextFramework, SaveFramework, the *Contracts* plugins, Consumables) depend on nothing of the game. Every other plugin may depend on them.
- **Automatic tests** of a plugin live in it (`Private/Tests/<Plugin>Tests.cpp`, names `GameCheck.<Plugin>.<Case>`) and leave with it. They use the test world of GameplayCore (`Testing/GameTestWorld.h`); running them: `Tools/GameTests/README.md`.
- **Feature plugins** depend on base plugins and, when one is built on another, on that lower feature (WeaponSystem on CombatCore, CreatureAI on EnemyAI, LootSystem on InventorySystem). Never on a plugin specific to this game, never on a bridge, never on the game module (`Tools/CodeChecks/check_layers.py` checks it).
- **Bridge plugins** (category `Gameplay|Bridges`) are the small glue between two feature plugins. Disable a bridge and the two features simply stop talking.
- Feature components are added to characters **in Blueprint**. The player pawn forwards its input to every component implementing `IInputReceiverInterface`, so a feature reacts to its own input tag without the player knowing it.
- Each plugin logs in its own category (`LogQuest`, `LogWeaponSystem`...).

## Base

| Plugin | Role |
|---|---|
| GameplayCore | Event bus, game clock, game texts (wording overrides), input receiver and action gate contracts, weighted random, one place to report noises (filtered by others, then heard by the AI), one place to ask before striking the player. |
| ContextFramework | Context stack per character: input mapping and receiver, camera, blocked actions, state tags. |
| SaveFramework | Game-agnostic save and persistence: continue in a fresh level, new game, backup file, placed and dropped actors of any kind. |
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
| InventoryConsumables | Consumables as items: use one from a slot, one key to heal, eat or change the battery. | GameplayCore, InventorySystem, Consumables |
| InventoryWeapons | Weapons as items: each found worn and different, with a few rounds; ammo items the weapons reload from. | InventorySystem, WeaponSystem |
| InteractionSystem | Focus trace, interact input, prompt widget. | GameplayCore, InteractionContracts |
| GameLocalization | Translations read from CSV files, one folder per language: no localization pass, no asset to touch, reloaded while playing. | none |
| PlayerHUD | On-screen display of the player (gauges, weapon, objective, prompt, notices, radio log), all in C++: elements come up when they change, everything can be hidden. Fed by bridges. | GameplayCore |
| PauseMenu | Pause menu (resume, save, load, options, quit) and the player's options, all in C++, no asset to edit: look sensitivity and inversion, keys to change in any Enhanced Input context, volumes, field of view, brightness, window, quality, language. Kept in GameUserSettings. Bridges add the save and their own options. | GameplayCore |
| BagScreen | What the player carries, in C++: every inventory, room left, description, actions; mouse, keyboard, gamepad; the clock goes on. Bridges bring the actions. | GameplayCore, InventorySystem |
| Accessibility | What a player may need to play at all: colour vision correction, less camera shake, softer flashes, press once instead of holding, sounds written on screen with an arrow. No menu included; kept in GameUserSettings. | GameplayCore |
| GamepadSupport | A gamepad for the whole game: buttons beside the keys, a held button for second uses, names and pictures of the buttons, steady stick look, vibration, pointer on mouse screens. Assets are not changed. | GameplayCore |
| TraversalSystem | Ladders, gaps, ducts on top of contexts. | ContextFramework, InteractionContracts |
| TraversalMoves | First-person traversal read from the level geometry, no animation needed: mantle (crouched under low headroom), vault, catch and hang from ledges (shimmy, climb, leap to the catwalk across), free ladders (a volume on any ladder mesh), sprint slide, prone, coyote time and jump buffer, rolls and hard landings. Rule volumes, actor tags, gates and filters forbid moves; AI noises and bus events. | GameplayCore |
| MovementSpeedSystem | Speed profiles and modifiers for player and AI, hold-to-run. | GameplayCore |
| Flashlight | Battery flashlight: toggle, dimmed beam, noisy hand crank. | GameplayCore |
| CameraFeel | Head bob, breathing, sprint FOV. | none |
| NeedsSystem | Needs on the game clock (stages, decay, modifiers, saved); hunger preset. | GameplayCore, SaveFramework |
| PlayerRecovery | No game over: during a mission take over the next crew member (body stays, can be carried to an infirmary), otherwise wake up at a recovery point. | GameplayCore |
| InputChallenge | Quick-time challenges (spam, hold, sequence). | GameplayCore, InputGlyphCore |
| InputGlyphCore | Key and action icons, of the device in hand. | GameplayCore |
| QuestSystem | Quests and objectives, driven by the event bus. | GameplayCore |
| DialogueSystem | Linear and branching dialogues, subtitles, voice lines. | none |
| GameplayOrchestrator | Data-driven scripting on the event bus. | GameplayCore |
| DayNightCycleSystem | Day/night widget on DaySequence. | DaySequence |
| Metro | Spline metro lines (stations, head train with accel/brake/dwell, chained wagons, ETAs, hold/release) and a saved metro network above them: stations to restart, tracks cut / damaged / locked behind a branch, trains that break down and are repaired on site, routes, platform announcements. | GameplayCore, InteractionContracts, SaveFramework |
| LightAwareness | Third-party (MIT) light detection. | none |
| Atmosphere | Fear: tension with build-up / peak / relax pacing fed by bus events, threats and darkness; ambience zones with tension-driven layers; scares placed around the listener; screen feedback. | GameplayCore |
| PacingDirector | Paces a whole game: calm, rise, crest, calm. Whatever strikes by itself asks first (beats of GameplayCore) and waits its turn, never longer than its limit; a long silence gets something small. Its rules run and are tested without the engine. | GameplayCore |
| SoundReactions | Sounds from data, without touching the systems that make them: bus events (what, where, how loud, how late), voices of actors heard before being seen (loops, breaths, footsteps by floor, driven by a speed or a Blueprint function), empty sound slots of any actor filled at runtime, reverb by area. | GameplayCore |
| LootSystem | Loot tables, searchable containers (noise, lock, saved contents), zone provider contract, searchable bodies. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| AccessControl | Locks: hierarchical keys, learned codes, noisy forcing with a tool, remote unlock. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ShopSystem | Currency as items (wallet), catalogs, glass display kiosk with a robotic arm and a hatch, selling valuables. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ZoneResources | Zones (`Zone.*` tags) with finite resource stocks shared by every system that takes from the world, zone volumes, "nearest zone that still has X" queries. | SaveFramework |
| Hydroponics | Farms that feed people: beds that grow, ripen and die with the water, light, nutrients and what invades them; control panel, saved, alive while their level is not loaded. | GameplayCore, InteractionContracts, SaveFramework |
| Provisions | What feeding a group costs: food that spoils in the warm, portions chosen by the command, shared hunger. Owns no stock. Saved. | GameplayCore, SaveFramework |
| SurfaceCrawler | Movement for small pawns that crawl on floors, walls and ceilings (or ground only, with slopes), smooth corners, falls when it lets go; procedural spider legs from simple meshes. | none |
| RemoteOperation | Remote-controlled machines driven from a held controller plugged into a port: screen view (camera feed drawn like a CRT with battery, signal, static, marks) or direct view (look at the machine for real while steering it). Battery, radio range through walls and relays, integrity, data-driven abilities (use, grab, lamp, scan and mark, lure, hop), the exposed body yanks the cable when hit. Any pawn can be a machine. | GameplayCore, InteractionContracts, InventorySystem |
| DeckMap | Stylised 3D map, floor by floor: rooms as extruded shapes on stacked decks pulled apart, links, route finding, live markers / zone states / route targets pushed by bridges (UDeckMapSubsystem), `UDeckMapTargetComponent` for any actor, UMG widget (orbit, zoom, deck focus, click, detail maps) and a ready-made screen widget. Maps imported from the plan editor's JSON. | GameplayCore (input contract) |
| CrewTalents | What makes each member of a group different: job, talents, flaws, fears, injuries that heal, experience, bonds, all in one data asset. Says how good someone is at something in a place, and what a team is worth. Saved. | GameplayCore, SaveFramework |
| CrewRelayChoice | Screen to choose who takes over when the player goes down, with what each one is good and bad at. Without it the fittest goes. | GameplayCore, PlayerRecovery |
| Dispatch | Send a crew on missions from a control room: roster (health, stress, fatigue, skills, gear), stores eaten every day, offers driven by needs, missions in stages with data-driven events and radio log, saved. The top-down control room (camera, cursor, map, UI) is a view on top. Works alone (fixed zones, infinite resources) or with bridges. | GameplayCore, SaveFramework |
| Passages | Elevators (glass ones too, stuck between floors on a power loss), bulkheads sealing on alerts with a loud manual crank, one-way chutes, crawl spaces and vent grilles (unscrewed from outside, kicked out from inside, open for good). Driven by bridges: power, seal orders, shortcuts, maps, creatures. | GameplayCore, InteractionContracts, SaveFramework |
| ServiceAutomata | Service robots and machines you ask for things (bartender, cleaner, porter, guide, room service, dispensers): requests and idle routines as lists of instanced steps in a profile, request buttons and call panels, spots and messes, power with battery and reboot, malfunctions (stutter, wrong or refused requests, noise the AI hears), saved. | GameplayCore, InteractionContracts, InventorySystem, Consumables, SaveFramework |
| ZeroGravity | Areas that lose their gravity (off, or unstable: cuts out and slams back): floating bodies that push off, grab and use small thrusters, drifting objects that fall when gravity returns, AI bodies that float or cling. Volumes, per-area states, event bus events. | GameplayCore, ContextFramework |
| PlanetWeather | Weather of a planet seen from space: data-driven events forecast ahead and played on the game clock (ramp in, peak, ramp out), effect channels other systems read, lightning strikes and interference bursts, a rig that draws an animated shell over the planet (storms, lightning, aurorae, veil) and drives the sun and planet-shine lights, an interference component for screens and speakers, saved. | GameplayCore, SaveFramework |
| Sabotage | A hidden culprit among suspects sabotages on the game clock: acts prepared then committed at placed sites, clues revealing the culprit's traits, alibis, testimonies that may be lies, catching it in the act, evidence board and suspect cards to accuse. | GameplayCore, InteractionContracts, SaveFramework |
| Survivors | Barricaded survivors talked to through an intercom: deals (bring an item, wait for an event) against items, money, knowledge, an open door or any bus event; trust; dishonest ones break promises. | GameplayCore, InteractionContracts, InventorySystem, SaveFramework |
| Intercom | Two-way intercom: boxes in the rooms, calls ringing at consoles, physical buttons (answer, questions, hang up), rings again then missed, caller profiles as data. Impostor calls (a stolen voice) can only replay heard lines and have no breath on the line; rationed. Heard voices saved. | GameplayCore, InteractionContracts, SaveFramework |
| CrewMoments | Moments with the crew in a hub (shared meal, records, keepsakes given back, sleep): lower stress and play short scenes where the crew confides (codes, clues, knowledge). Crew comes from a provider interface. Saved. | GameplayCore, InteractionContracts, InventorySystem, SaveFramework |
| Upgrades | Progression with scavenged materials: data-driven upgrade trees (material costs, stat modifiers, work hours on the game clock, prerequisites, schematics to find), crafting recipes, salvage, workbench with a built-in screen, saved. Applied to gear by extensions that bridges provide. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| Onboarding | Teach the game without help screens: lessons as data (right moment, proof, hint ladder from a voice line to a blinking console to a discreet text), learned alone = never taught, scenario of the opening hour, wrong moments (a lesson waits while the player is away), hint mode setting (full, diegetic, off). Saved. | GameplayCore, SaveFramework |
| Terminals | Retro CRT control terminals, keyboard only: pages, mails and files, folders and files locked by passwords the player finds in the world (Tab types a learned code), accounts and badges with rights, lockout and alarm, live camera feeds, commands sent to handlers (lock, function, bus event, learn), signal loss and power, saved. Extension slot for future in-terminal steps. | GameplayCore, ContextFramework, InteractionContracts, SaveFramework |
| CreatureNests | Nests that grow and spread through zones on the game clock (seed, growing, mature) and weigh on their zone (pressure). Abstract in zones, shown on sites placed by hand when the level is loaded; let creatures out; destroyed by fire, explosives, light or bullets with resistances per kind; hazard component; abstract purge; saved. | GameplayCore, SaveFramework |
| OrganicGrowth | A living growth that spreads through areas with game time: hearts make an area grow, overgrown areas feed their neighbours, stages (spores, creeping, overgrown, consumed) read by placed growth (veins, obstructions closing doorways, breaches eating through panels to open new paths). Cut it (regrows) or burn it (hand torch, fire; stays away longer), kill its hearts. Saved. | GameplayCore, SaveFramework |
| ApexCreature | One rare creature for the whole game: hunger on the game clock, travels from zone to zone without any level loaded, omens before it takes a body, leaves fed, starved, driven off or bored. Lures, a body made of light, bus events. Its body and AI are up to the game. Saved. | GameplayCore, SaveFramework, InteractionContracts |
| RepairPoints | Things to repair on site by hand: hold the place for a while, noisy, pauses when the worker walks away and keeps its progress; recipes as data (parts used up, patched-up repairs that do not last, points to hold together); asked for by bridges (a mission, an incident); ready-made actor with a status light. | GameplayCore, InteractionContracts |
| StoryArchive | A story told in fragments, as data: what was found (read, noticed, heard), leads to what was not, questions the player puts together, a page on screen to read. Saved. | GameplayCore, SaveFramework |
| Endings | How a game can end, as data: stages of a final decision, choices with what the player must know, a wait on the game clock, epilogues that only tell what is true in this game. Never forced, the game goes on after. Saved. | GameplayCore, SaveFramework |
| CrewVoices | What the characters say and when: a book of lines as data, chosen by the moment, who is there, their stress and who the player is; never the same twice in a row, silences, small talk. Text first, recorded voices later. Saved. | GameplayCore, SaveFramework |
| Stealth | Hiding: exposure, noise meter, breath to hold, hiding spots, things to throw as a lure, noisy floors, background hum. Bridges tell the AI. Saved. | GameplayCore, LightSense, InteractionContracts, SaveFramework |

## Features specific to this game

| Plugin | Role | Depends on |
|---|---|---|
| ShipWorld | The ship: rooms, lights, broadcast, incidents, world state save. | SaveFramework |
| ShipMission | A mission run with the ship clock and escalation cues: ordered steps, event objectives, offers on a dashboard with notes from other plugins, missions lost without a game over. | GameplayCore |
| MissionCampaign | Which mission comes next: problems that open one after the other, nearest first, a limited window each without a countdown, a lasting cost and an aftermath further away when lost, patched-up repairs that give way, returns with less time. Effects brought by bridges. Saved. | GameplayCore, ShipMission, SaveFramework |
| ShipShortcuts | Shortcuts opened once and saved: barred doors, folding ladders, debris to clear, and how far each zone is now. | SaveFramework, GameplayCore, InteractionContracts |
| CrewRescue | Lost crewmates to hire: rescue sites in locked rooms, hidden keys, distress calls, requirements, return to the control room. | GameplayCore, InventorySystem, InteractionContracts, SaveFramework |
| ShipLife | Living ship: data-driven small events at hand-placed markers filtered by ship state; readable documents and audio logs. | GameplayCore, InteractionContracts, SaveFramework |

## Bridges

| Plugin | Connects |
|---|---|
| ItemSystem | Inventory and interaction: pickups in the world. |
| FlashlightConsumables | Flashlight and consumables: a battery recharges the flashlight. |
| NeedsConsumables | Needs and consumables: food restores satiety. |
| MissionShipWorldBridge | Mission cues and the ship (speakers, power cuts). |
| MissionSaveBridge | Saves the mission dashboard and the running mission. |
| MissionDialogueBridge | Missions and dialogue: the lines of the mission cues on the radio, with who speaks. |
| MissionShopBridge | Missions and money: the reward of a mission goes into the player's wallet. |
| MissionCampaignShipWorldBridge | The campaign and the ship: its problems start and end incidents; random incidents wait while it keeps the player busy. |
| MissionCampaignZoneBridge | The campaign and zones: stocks lost or found, danger, zones put on the map. |
| RepairPointsMissionBridge | Repairs and missions: a repair point with a Mission Objective breaks for the mission and completes it; the parts to bring are on the dashboard. |
| RepairPointsInventoryBridge | Repairs and the inventory: the parts of a repair are counted and taken in the inventories of the player. |
| RepairPointsZoneBridge | Repairs, missions and zones: the dashboard says which known zones still have the parts. |
| RepairPointsShipWorldBridge | Repairs and the ship: a repair point breaks with the incidents of its zone and ends them once repaired. |
| GameLoopChecks | Automatic tests that need several systems at once (`Tools/GameTests`). Nothing for the player, absent from Shipping. |
| AtmosphereShipWorldBridge | Atmosphere and the ship: lamps sputter / black out / cascade on scares, darkness feeds tension, intercom voices on speakers. |
| AtmosphereZoneBridge | Atmosphere and zones: every zone volume gets the ambience its zone has in the config, with another one without power. |
| SoundReactionsZoneBridge | Sound reactions and zones: reverb and default floor follow the zone of the listener. |
| CreatureShipWorldBridge | Creatures and the ship: territories hit by a light incident (power cut) wake their creatures and raise aggression. |
| PacingAtmosphereBridge | Pacing and fear: fear measures the moment, the phases of Atmosphere follow the director, a scare against a long silence. |
| PacingCreatureBridge | Pacing and creatures: bolder as the tension rises or after a long silence, shyer when the player is in a bad way. |
| PacingShipLifeBridge | Pacing and ship life: a small event against a long silence. |
| PacingZoneBridge | Pacing and zones: where the player is in a refuge. |
| PacingCombatBridge | Pacing and health: longer calms for a wounded player. |
| StealthCreatureBridge | Stealth and creatures: the dark shortens their senses, walls muffle, they go to noises and search hiding spots. |
| StealthShipWorldBridge | Stealth and the ship: the machines of each zone cover quiet noises while they have power. |
| StealthDialogueBridge | Stealth and dialogue: the player's radio is heard around them. |
| StealthFlashlightBridge | Stealth and the flashlight: dimmed, it shows less. |
| PlayerHUDStealthBridge | HUD and stealth: exposure, noise, breath, things to throw. |
| MetroShipWorldBridge | Metro and the ship: lines held during transit incidents; stations dark in power cuts; tracks cut by transit incidents, damaged by hull breaches and fires; broken trains and damaged tracks become dashboard incidents (Dispatch repair offers) and resolving them repairs the metro. |
| DeckMapMetroBridge | Deck maps and the metro: a pin per station (in service, dark, to restart), broken trains, metro links blocked while their track is closed. |
| DeckMapShortcutsBridge | Deck maps and shortcuts: routes through the open ones only, a marker on the ones spotted. |
| DispatchShortcutsBridge | Dispatch and shortcuts: shorter trips through what the player opened, teams point out unknown ones. |
| TerminalsShortcutsBridge | Terminals and shortcuts: the list of the known ones, and how to open them. |
| RepairPointsShortcutsBridge | Repairs and shortcuts: a repair point tagged as a shortcut opens it (elevator relays). |
| TraversalMovesShortcutsBridge | Traversal and shortcuts: a ladder volume works once its shortcut is open. |
| ShortcutsMissionBridge | Shortcuts and missions: the dashboard says how far a mission is, and which shortcut would help. |
| ShortcutsDialogueBridge | Shortcuts and dialogue: a line on the radio when one opens. |
| DispatchMetroBridge | Dispatch and the metro: zones served from the home station are reached faster, teams say they ride the metro, network announcements on the dispatch log. |
| MetroCreatureBridge | Creatures and the metro: a train stopped dead in a creature territory wakes its creatures, makes lights sputter and raises aggression. |
| DeckMapShipWorldBridge | Deck maps and the ship: power cuts darken their zone, other incidents pulse red. |
| DeckMapShipMissionBridge | Deck maps and missions: pending objectives as markers, route to the nearest one, then to the return area. |
| DeckMapPlayerRecoveryBridge | Deck maps and the crew relay: downed crew members as markers, route to the nearest one, to an infirmary bed while carrying. |
| PlayerRecoveryInteractionBridge | Crew relay and interaction: carry a body, put it down, lay it on an infirmary bed with the interact key. |
| PlayerRecoverySaveBridge | Saves the crew relay: who the player controls, the bodies of each level and what they carry. |
| PlayerRecoveryDialogueBridge | Crew relay and dialogue: subtitles when someone goes down, takes over, is saved. |
| PlayerRecoveryMissionBridge | The crew relay and missions: when the player falls on the way back with the repair done, the repair log stays on the body and must be fetched before the mission ends. |
| InventorySaveBridge | Saves the inventories of the persistent actors (player, bodies) and the placed item containers. |
| ItemSaveBridge | Saves the items lying in the levels: picked up, half-taken, dropped. |
| CombatSaveBridge | Saves the health (and other listed attributes) of the persistent actors; no save while the player is dying. |
| CreatureSaveBridge | Saves the placed creatures: dead, wounded, where they are. |
| RemoteOperationSaveBridge | Saves the remote-controlled machines: position, battery, damage, dock. |
| RepairPointsSaveBridge | Saves the work done on the repair points. |
| DispatchDeckMapBridge | Dispatch and deck maps: offers, teams out and missing crew on their zone; clicking one opens its Dispatch details. |
| OrchestratorQuestBridge | Orchestrator actions Start / Stop Quest. |
| OrchestratorDialogueBridge | Orchestrator action Start Dialogue. |
| OrchestratorSaveBridge | Saves the orchestrator world state. |
| QuestSaveBridge | Saves the quests. |
| GameClockSaveBridge | Saves the game clock. |
| NeedsCombat | Needs and health: a need stage drains or restores health. |
| NeedsMovement | Needs and movement: a need stage slows down, sprinting drains needs faster. |
| RecoveryCombat | Player recovery and combat: death starts the black-out and revives at the recovery point. |
| OrchestratorShipBridge | Orchestrator actions for the ship: incidents, power, missions. |
| DispatchPlayerRecovery | Dispatch and player recovery: the next crew member taken over comes from the Dispatch crew. |
| DispatchInventoryBridge | Dispatch and inventory: items with a Dispatch Gear fragment equip crew members, Dispatch Supply items become control room stores, armory deposit / withdraw. |
| ZoneLootBridge | Zone resources and loot: containers draw their items from the zone's finite stocks (Zone Loot item fragment). |
| DispatchZoneBridge | Dispatch and zone resources: missions go to the most logical known zone that still has the resource, hauls deplete that zone, reported danger and lost crew raise a zone's danger. |
| DispatchMissionBridge | Dispatch and missions: one problem, two ways. A team sent sets the matching mission aside, a team that fails gives it back; supply runs and scouting can be done in person. |
| DispatchDialogueBridge | Dispatch and dialogue: the crew sent out is heard on the radio, with subtitles, wherever the player is. |
| CrewVoicesDialogueBridge | Crew voices and dialogue: what the crew says is heard on the radio, with subtitles. |
| CrewVoicesDispatchBridge | Crew voices and Dispatch: the crew alive, at home and how stressed; the teams out there in their own words. |
| CrewVoicesMissionBridge | Crew voices and missions: where the player is, on which mission; mission lines fitted to who is there. |
| CrewVoicesPlayerRecoveryBridge | Crew voices and the crew relay: who the player controls, words when a body is found and carried. |
| DispatchShipWorldBridge | Dispatch and the ship's incidents: incidents on the dispatch log, teams out where an incident starts lose success chance and gain stress, power / fire / hull / gravity incidents become repair offers in their zone, a successful repair resolves them. |
| PassagesShipWorldBridge | Passages and the ship: power cuts stop elevators (a moving cabin gets stuck) and motorised bulkheads, fires and Bulkhead incidents seal their zone. |
| PassagesShortcutsBridge | Passages and shortcuts: an opened grille / hatch / chute unlocks its shortcut, an unlocked shortcut opens its passages. An elevator is out of service until its shortcut is unlocked. |
| DeckMapPassagesBridge | Deck maps and passages: opened grilles and chutes reveal their link, sealed bulkheads and stuck elevators block theirs. |
| PassagesCreatureBridge | Creatures and passages: behaviour Travel Through Vents (in at one vent, knocking through the ducts, out near the player). |
| ServiceShipWorldBridge | Service automata and the ship: power cuts in their zone cut their mains (battery, freeze, reboot). |
| PlanetWeatherShipWorldBridge | Weather and the ship: interference bursts sputter the lamps near the player, weather events start incidents (rules in settings). |
| PlanetWeatherCreatureBridge | Weather and creatures: Agitation and Darkness raise the threat director's aggression. |
| PlanetWeatherDispatchBridge | Weather and the Dispatch: forecasts on the log, static on the radio, lower success and more stress for teams out in a storm. |
| PlanetWeatherAtmosphereBridge | Weather and fear: Dread and Darkness add lasting tension, starts and strong strikes a jolt. |
| PlanetWeatherDeckMapBridge | Weather on the ship map: a pin with the forecast, notes and danger on zones exposed to the sky. |
| PlanetWeatherFlashlightBridge | Interference bursts make the player's flashlight flicker. |
| ServiceZoneBridge | Service automata and zone resources: step Take Zone Resource (dispensers run dry with the zone), zone of a walking robot. |
| ZeroGravityShipWorldBridge | Zero gravity and the ship: incidents reaching the gravity make their zone unstable or weightless, gravity generator panel to repair it. |
| ZeroGravityCreatureBridge | Zero gravity and creatures: Weightless / Adrift brain states, Zero-G Lunge behaviour. |
| ZeroGravityWeaponsBridge | Zero gravity and weapons: firing while floating pushes you backwards. |
| ZeroGravityCombatBridge | Zero gravity and health: hard impacts (walls, falls when gravity returns) hurt. |
| ZeroGravityUpgradesBridge | Zero gravity and upgrades: the suit's thrusters, grip, push-off and impact tolerance improve at the workbench (Stat.Suit.*). |
| SabotageShipWorldBridge | Sabotage and the ship: acts become incidents in their zone (power cut by default), an "unauthorized access" alert while one is prepared (never for the ship's AI), repaired sabotage noted on the board. |
| SurvivorsSabotageBridge | Survivors and sabotage: a survivor can be the culprit (away while preparing, noted when it does not answer), answering gives an alibi, meeting puts it on the board, detained or hostile after an accusation, deal reward "Sabotage testimony". |
| SurvivorsShipWorldBridge | Survivors and the ship: deal condition "Power on in a zone", intercoms dead during a power cut of their zone. |
| CrewRescueIntercomBridge | Crew rescue and intercom: lost crewmates call the control room from the nearest box; missed calls count until the crewmate is taken; their voices feed what impostors can replay. |
| CreatureIntercomBridge | Creatures and intercom: behaviour Fake Intercom Call (the Mimic calls with a stolen voice, then waits in ambush by the box). |
| DispatchCrewMoments | Dispatch and crew moments: the Dispatch crew, its stress, the control room stores and sleep (RestAgent) are the moments' crew. |
| FlashlightUpgradesBridge | Upgrades and flashlight: battery, drain, brightness, range, beam, shielding against interference. |
| WeaponUpgradesBridge | Upgrades and weapons: magazine, reload, reserve, durability, wear, jams, spread (per weapon or all); recipes that patch up, overhaul or strip a weapon. |
| DispatchWeaponsBridge | Dispatch and weapons: the player's weapons go to the control room armory and back with their wear; armory rack. |
| WeaponSaveBridge | Save and weapons: the weapons a character carries and the ones on the floor, with wear, rounds and quirks. |
| CreatureCombatBridge | Creatures and combat: armour and weaknesses per kind, stagger, flight, attention to the shooter, brain stopped at death. |
| ShopUpgradesBridge | Upgrades and shop: prices in credits paid from the wallet. |
| DispatchUpgradesBridge | Upgrades and Dispatch: workbenches use the parts the crew brought back to the control room stores. |
| OnboardingDialogueBridge | Onboarding and dialogue: onboarding lines on the radio (Comms), speakers mapped by id (MERIDIAN the ship AI, Mara). |
| OnboardingShipBridge | Onboarding and the ship: scenario cues cut power or offer missions. |
| OnboardingDispatchBridge | Onboarding and Dispatch: a scenario cue puts a crew mission on the board. |
| IntercomDialogueBridge | Intercom and dialogue: what is said on the consoles as subtitles. |
| PlayerHUDCombatBridge | The player's health on the HUD (gauge `Health`), darker screen edges on a hit, no HUD on a dead body. PlayerHUD + CombatCore. |
| PlayerHUDNeedsBridge | One gauge per Need component of the player (its id is the end of the need tag: `Hunger`), with the stage in words. PlayerHUD + NeedsSystem. |
| PlayerHUDFlashlightBridge | The battery of the flashlight (gauge `Flashlight`), only while the player has one. PlayerHUD + Flashlight. |
| PlayerHUDWeaponsBridge | The weapon in hand: name and quirks, rounds or heat, wear, jam, reload. It turns off the status line of the Weapon Trigger component, which says the same. PlayerHUD + WeaponSystem. |
| PlayerHUDMissionBridge | The running mission: steps to do and done, way back, parts to bring. The time left is the word of the dashboard notes, never a countdown. PlayerHUD + ShipMission. |
| PlayerHUDInteractionBridge | What the player can do with what they look at, with its key, in place of the prompt widget of the Interaction component. Disable it and that widget comes back. Choose the input action in Project Settings > Game > Player HUD Interaction. PlayerHUD + InteractionSystem. |
| PlayerHUDShortcutsBridge | HUD and shortcuts: a bar while the player opens one. |
| PlayerHUDConsumablesBridge | HUD and quick use: says why the key to heal, eat or change the battery did nothing. |
| PlayerHUDItemsBridge | A line on the HUD when something picked up does not fit in the bag. |
| BagScreenConsumablesBridge | Bag and consumables: treat a wound, eat, change the battery. |
| BagScreenItemsBridge | Bag and items: put down one, or the pile. |
| BagScreenWeaponsBridge | Bag and weapons: wear, rounds, take in hand, put away, unload, put down, exchange. |
| BagScreenCombatBridge | Bag and combat: a hit closes it. |
| PlayerHUDStoryBridge | A line on the HUD when a fragment joins the file, or when a question can be answered. PlayerHUD + StoryArchive. |
| StoryShipLifeBridge | Story and ship life: notes and recorders open on the page of the story reader; Story Document, a note whose words come from the archive. |
| StoryTerminalsBridge | Story and terminals: the file (questions, leads, timeline, putting the pieces together). |
| EndingsTerminalsBridge | Endings and terminals: the choices of the final decision on a page of a terminal. |
| EndingsShipWorldBridge | Endings and the save of the game: "New game" at the end of an epilogue. |
| StoryDialogueBridge | Story and dialogue: fragments that are heard, on the radio with subtitles. |
| PlayerHUDRepairBridge | A bar for the repair in progress, another for a point that only holds for a moment. PlayerHUD + RepairPoints. |
| PlayerHUDDialogueBridge | The last radio messages, shown with the check key. The subtitle of the line being said stays that of DialogueSystem. PlayerHUD + DialogueSystem. |
| PauseMenuShipWorldBridge | Save, Load, Save and quit in the pause menu, on the game's save slot. PauseMenu + ShipWorld. |
| PauseMenuDialogueBridge | Subtitles in the options (shown, size, background), with an example on screen. PauseMenu + DialogueSystem. |
| PauseMenuPlayerHUDBridge | The HUD in the options (shown, size, opacity, background) and its check keys in the list of keys. PauseMenu + PlayerHUD. |
| PauseMenuCameraFeelBridge | An option to stop the camera from swaying. PauseMenu + CameraFeel. |
| PauseMenuOnboardingBridge | The tutorial in the options: how much help, skip the opening, be told again; pages shown published on the bus. PauseMenu + Onboarding. |
| PauseMenuAccessibilityBridge | The Accessibility page of the options. PauseMenu + Accessibility. |
| PauseMenuGamepadBridge | The gamepad in the options: names of the buttons, vibration, one-press run and crouch, buttons to change. PauseMenu + GamepadSupport. |
| AccessibilityIntercomBridge | A ringing intercom console, written on screen with an arrow. Accessibility + Intercom. |
| AccessibilitySoundBridge | What Sound Reactions plays, written on screen for players who do not hear it. Accessibility + SoundReactions. |
| PlayerHUDOnboardingBridge | The on-screen hints of the tutorial as notices, unless the tutorial has its own hint widget; key names for the device in use; the check key as a lesson. PlayerHUD + Onboarding. |
| SurvivorsDialogueBridge | What barricaded survivors say, as subtitles. Without it, debug text only. Survivors + DialogueSystem. |
| CrewRescueDialogueBridge | What lost crewmates say, as subtitles, if they are close enough to be heard. Without it, debug text only. CrewRescue + DialogueSystem. |
| CrewMomentsDialogueBridge | The lines of the shared crew moments, as subtitles. Without it, debug text only. CrewMoments + DialogueSystem. |
| OnboardingIntercomBridge | Onboarding and intercom: action Intercom Call (a crewmate calls the control room, answering it is the lesson). |
| OnboardingDeckMapBridge | Onboarding and deck maps: actions Map Route / Map Marker; map clicks published on the bus (Event.DeckMap.*). |
| OnboardingCombatBridge | Onboarding and health: condition Player Health Below (the moment to teach healing). |
| TerminalsOnboardingBridge | Terminals and onboarding: a page that keeps every advice the player has met. |
| OnboardingLightSenseBridge | Onboarding and light sense: condition Player In Darkness (the moment for the flashlight). |
| TerminalsShipWorldBridge | Terminals and the ship: cut, restore, toggle or reroute power per zone (a reroute takes it from another zone), open and close ship doors, incident dashboard; terminals go dark in a power cut and blur during chosen incidents. |
| TerminalsMissionBridge | Terminals and missions: the control room dashboard (missions waiting, take one, objectives). |
| TerminalsDispatchBridge | Terminals and Dispatch: a sheet per offer (who goes, with what gear, what it changes), reports, call a team back, ask for a resource, hand supplies over, armory. |
| TerminalsAccessBridge | Terminals and access control: release or engage access locks remotely, key badges in the inventory log in, codes learned by Access count on terminals. |
| TerminalsZeroGravityBridge | Terminals and zero gravity: switch an area's gravity off, unstable or back (saved); a failing generator still wins. |
| TerminalsPassagesBridge | Terminals and passages: call elevators, seal or unseal a zone's bulkheads, override a bulkhead, open a passage. |
| TerminalsPlanetWeatherBridge | Terminals and planet weather: storm interference blurs terminal screens, interference bursts make them lose the signal. |
| RemoteDrones | Remote operation and surface crawler: ready-made spider drone (walls, ceilings, ducts) and remote cart (driven by sight). |
| RemoteOperationCombatBridge | Remote operation and health: health lost by the operator's body yanks the controller cable. |
| RemoteOperationCreatureBridge | Remote operation and creatures: creatures touching a driven machine damage it. |
| RemoteOperationShipWorldBridge | Remote operation and the ship: control stations, ports and radio relays tagged with a zone lose power during its power cuts (links through them drop). |
| TraversalMovesPassagesBridge | Traversal moves and passages: no mantle, ledge hang, ladder or slide while crawling in a duct; prone can be neither started nor left inside. |
| TraversalMovesZeroGravityBridge | Traversal moves and zero gravity: a floating body does no traversal move; losing gravity on a ladder or a ledge lets go. |
| TraversalMovesCreatureBridge | Traversal moves and creatures: PreyClimbing / PreyProne brain states, Ambush Climber behaviour (waits where the climb ends). |
| TraversalMovesCombatBridge | Traversal moves and health: hard landings hurt (softened by a roll). |
| CreatureNestsZoneBridge | Nests and zone resources: pressure raises the zone's danger, nests eat the zone's stocks every game hour, sites take the zone volume they stand in. |
| CreatureNestsDispatchBridge | Nests and the Dispatch: teams out near a growing nest lose odds, teams back report nests, purge offers for known infestations, a purge burns nests; log lines. |
| CreatureNestsCreatureBridge | Nests and creatures: nest creatures live in the territory around their nest, creatures rush to a nest under attack, nests raise aggression. |
| CreatureNestsLightSenseBridge | Nests and light: strong light (lamps, flashlight, flares) hurts nests and slows their growth. |
| CreatureNestsCombatBridge | Nests and weapons: impacts hurt the nest hit (weapons that burn also count as fire), explosions hurt every nest in their radius (CombatCore's damage broadcast). |
| CreatureNestsShipWorldBridge | Nests and incidents: nests grow faster in zones left dark, fire incidents burn their zone's nests. |
| CreatureNestsGrowthBridge | Nests and organic growth feed each other: nests thrive where it grows and bring its spores, a swallowed zone hatches a nest, burning a zone back burns its nests. |
| OrganicGrowthShipWorldBridge | Organic growth and the ship: power cuts speed it up, fires burn it back, hull breaches chill it; an overgrown zone gets an Incident.Growth (lights, then doors and power) that a repair holds off for a few hours; zone neighbours become growth links. |
| OrganicGrowthPassagesBridge | Organic growth and passages: bulkheads of consumed zones are sealed by it; a breach it eats open opens the passages with the same link tags. |
| OrganicGrowthWeaponsBridge | Organic growth and weapons: blades cut it, fire burns it, clubs and bullets barely hurt it; cutting it wears blades. |
| OrganicGrowthDeckMapBridge | Organic growth and the deck map: infested rooms tinted by level, stage and living hearts in their info. |
| OrganicGrowthZoneBridge | Organic growth and zone resources: food, medicine and parts spoil where it grows; its zones get more dangerous. |
| HydroponicsShipWorldBridge | Farms and the ship: power cuts stop them, water problems dry them, fires and breaches damage the crops. |
| HydroponicsGrowthBridge | Farms and organic growth: it invades them; weeding pushes it back. |
| HydroponicsZoneBridge | Farms and zone resources: ripe beds are the food stock of their zone. |
| HydroponicsInventoryBridge | Farms and the bag: harvests become items, carried compost feeds the crops. |
| HydroponicsDispatchBridge | Farms and the Dispatch: missions to restart, tend and harvest them. |
| ProvisionsDispatchBridge | Provisions and the Dispatch: portions, spoiled stores, hunger that scares the crew and makes it fail. |
| ProvisionsZoneBridge | Provisions and zone resources: food left in the zones spoils. |
| ProvisionsShipWorldBridge | Provisions and the ship: a cold store without power is a warm one. |
| TerminalsProvisionsBridge | Terminals and provisions: stores, days left, hunger, choice of portions. |
| TerminalsHydroponicsBridge | Terminals and farms: state, crops, next crop. |
| NeedsNoise | Needs and creatures: a starving stomach growls, and creatures hear it. |
| OrganicGrowthShortcutsBridge | Organic growth and shortcuts: a breach it eats open unlocks the shortcuts named in its link tags. |
| ApexCreatureAIBridge | Apex creature and creature AI: a brain that only perceives light (seek and drink lamps, lures, lit players), its appearance spot, other creatures lying low around it, weapons driving it off. |
| ApexCreatureShipWorldBridge | Apex creature and the ship: a zone without current is closed to it and starves it, lamps surge near it and die when drunk, it may leave a power cut behind; the nearest lamp names the player's zone in levels without zone volumes. |
| ApexCreatureFlashlightBridge | Apex creature and the flashlight: brighter and thirstier near it, battery drained when caught. |
| ApexCreatureZoneBridge | Apex creature and zones: volumes locate the player, definitions name the zones, its zone gets more dangerous. |
| ApexCreatureDispatchBridge | Apex creature and the Dispatch: unexplained surges on the log, teams out in its zone hit, scared and talking on the radio. |
| ApexCreatureNestsBridge | Apex creature and nests: its light burns the nests of the zones it enters and stops their growth. |
| ApexCreatureGrowthBridge | Apex creature and organic growth: the growth dries up a little where it fed. |
| ApexCreatureMetroBridge | Apex creature and the metro: it travels along open tracks, and the stations announce an abnormal voltage. |
| CrewTalentsDispatchBridge | Crew talents and the Dispatch: chances, durations, loads, wounds and stress of the teams; experience, bonds and injuries from missions; the lines of the crew sheet. |
| CrewTalentsPlayerRecoveryBridge | Crew talents and the crew relay: who the player is now, how fast they carry a body, the bond of a rescue. |
| CrewTalentsZoneBridge | Crew talents and zones: the traits of the zone the player is in wake their fears and talents. |
| CrewTalentsRepairBridge | Crew talents and repair points: how fast the player repairs, experience for each repair. |
| CrewTalentsWeaponsBridge | Crew talents and weapons: spread and reload time in the player's hands. |
| CrewTalentsCombatBridge | Crew talents and health: damage the player takes, what a medkit gives back. |
| CrewTalentsInventoryBridge | Crew talents and the inventory: more or fewer slots. |
| PlayerHUDCrewTalentsBridge | Who the player is after a relay, and their fears when they wake, as notices. PlayerHUD + CrewTalents. |
| ApexCreatureDeckMapBridge | Apex creature and the deck map: the zone it is in shows an unexplained power surge. |

## The game module

`Source/Millionnaires` only keeps what is specific to this game and glues plugins together: the player and enemy base classes, the player controller (input routing, dispatch and mission phases), the character definition and stats, the status attribute set, the ship screen actor, game consumable effects (health, battery) and debug commands.
