# Hydroponics

Farms that feed people. A farm is a zone with beds; each bed grows, ripens, waits, then dies, with the water, light, nutrients and infestation of its farm. Farms live in the subsystem, so they grow while their level is not loaded; the actors only show them.

## Use it

1. *Project Settings > Hydroponics*: crops (`Crops`) and farms (`Farms`: zone, beds, running or not, first crop).
2. Place one `Hydroponic Control Panel` (restart, pour compost, choose the crop) and a `Hydroponic Bed` per bed (`Zone`, `Bed Index`, meshes on `Tray` and `Plants`).
3. Tell it what goes wrong: `SetPower`, `SetWaterSupply`, `SetInfestation`, `DamageCrops`. Bridges do it in this project.
4. This plugin owns no item and no stock: bind `GiveProduce`, `TakeCompost` and `CountCompost` (C++) to give them. Without them a harvest only empties the bed.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Hydroponics`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AHydroponicBed` | One bed of a farm, placed by hand: the tray, the plants (scaled with their growth) and the grow light. |
| `AHydroponicControlPanel` | The desk of a farm, placed by hand. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UHydroponicsSubsystem` | The farms of the game: beds that grow food as long as somebody looks after them. |

### Project Settings pages

| Class | |
|---|---|
| `UHydroponicsSettings` | Project Settings > Game > Hydroponics. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Hydroponics.Prompt.Clear`, `Hydroponics.Prompt.Dark`, `Hydroponics.Prompt.Dry`, `Hydroponics.Prompt.Empty`, `Hydroponics.Prompt.Growing`, `Hydroponics.Prompt.Harvest`, `Hydroponics.Prompt.Infested`, `Hydroponics.Prompt.Levels`, `Hydroponics.Prompt.NoPower`, `Hydroponics.Prompt.Panel`, `Hydroponics.Prompt.Start`, `Hydroponics.Prompt.Starting`

### Gameplay tags it defines

`Event.Hydroponics.BedLost`, `Event.Hydroponics.Harvested`, `Event.Hydroponics.Ripe`, `Event.Hydroponics.Started`, `Event.Hydroponics.Tended`, `Event.Hydroponics.Trouble`, `Hydroponics.Trouble.Infestation`, `Hydroponics.Trouble.Light`, `Hydroponics.Trouble.Nutrients`, `Hydroponics.Trouble.Water`

### Console commands

`hydro.advance`, `hydro.crop`, `hydro.feed`, `hydro.list`, `hydro.ripen`, `hydro.start`

<!-- END GENERATED -->
