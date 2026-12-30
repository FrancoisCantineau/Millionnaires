# RepairPoints

Things to repair on site, by hand: hold the place for a while, the work makes noise, walking away pauses it and keeps the progress. Whoever needs the repair (a mission, a ship incident...) says so through a bridge; the plugin publishes Event.Repair.* on the gameplay event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/RepairPoints`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `URepairPointComponent` | A thing to repair on site: an invisible box the player uses. |

### Actors to place or subclass

| Class | |
|---|---|
| `ARepairPoint` | A ready-made thing to repair: a mesh, a status light (red and blinking = broken, amber = being repaired, amber and blinking faster and faster = holds for now, green = fine) and the repair point. |

### Data assets to create

| Class | |
|---|---|
| `URepairRecipe` | How a repair goes, as data: how long, how loud, which parts, whether it can be patched up without them, whether it slips back. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `URepairPointsSubsystem` | The repair points of the level, for bridges: which ones exist, when one appears (level streamed in), when one is repaired. |

### Project Settings pages

| Class | |
|---|---|
| `URepairPointsSettings` | Project Settings > Game > Repair Points. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Repair.Part`, `Repair.Prompt.Makeshift`, `Repair.Prompt.Missing`, `Repair.Prompt.Resume`, `Repair.Prompt.Start`, `Repair.Prompt.Stop`, `Repair.Prompt.WithParts`

### Gameplay tags it defines

`Event.Repair.Done`, `Event.Repair.Held`, `Event.Repair.Makeshift`, `Event.Repair.Paused`, `Event.Repair.Slipped`, `Event.Repair.Started`

### Console commands

`repair.finish`, `repair.list`

<!-- END GENERATED -->
