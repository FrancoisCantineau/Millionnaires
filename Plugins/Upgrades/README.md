# Upgrades

Player progression with scavenged materials. Data-driven upgrade trees (ranks with material costs, stat modifiers, work time, prerequisites, schematics to find), crafting recipes, salvage of broken items, and a workbench actor with a ready-made screen. Upgrades are saved and applied to equipment by small extension classes that bridges provide (flashlight, weapons...).

## How it works

- **Materials are items** (`UItemDefinition`, stackable, tag `Item.Material`). Anything can be a cost. Put them in loot
  tables or containers like any item.
- **`UUpgradeDefinition`** (data asset): an id tag, ranks bought in order. Each rank has a price (materials, optional
  money), work hours on the game clock, stat modifiers (`Stat.*` tag, Add then Multiply) and granted tags. Optional:
  `Subjects` (only this weapon data / this item), required upgrades, required station tags, a `Schematic` to find first.
- **`UCraftRecipe`**: materials in, items out, and/or an `Action` tag a bridge performs (repair...).
- **Salvage**: an item with an `Upgrade Salvage` fragment can be taken apart at the bench for its yield.
- **Plans**: an item with an `Upgrade Schematic` fragment teaches schematics when the bench is opened. Knowledge learned
  on the event bus (`Event.Knowledge.Learned`) with the same tag teaches it too.
- **`AUpgradeWorkbench`**: place it, use it. Its `Storage` inventory is the workshop shelf (counts for prices, receives
  what does not fit in the bag). Without a Widget Blueprint the built-in screen is used.
- **`UUpgradeReceiverComponent`** on the characters whose gear is upgraded. Upgrades belong to the player's side, not
  to one character (take over another crew member: same workshop).
- **Extensions** (`UUpgradeExtension`): the only way the plugin touches the game. Bridges subclass it to apply stats
  (flashlight, weapons), provide money (shop), shared stocks (Dispatch) or recipe actions. Found automatically.

Order of payment: the user's inventories, then the station's storage, then extension stocks. Prices are checked again
when paying. Jobs (work hours) follow the game clock and keep running while away; `MaxParallelJobs` limits them.

Console: `upgrade.list`, `upgrade.give <Upgrade.Id> [rank]`, `upgrade.learn <Schematic.Tag>`, `upgrade.finish`, `upgrade.reset`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Upgrades`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UUpgradeReceiverComponent` | Put it on the characters whose gear should be upgraded (the player, the crew members you take over). |

### Actors to place or subclass

| Class | |
|---|---|
| `AUpgradeWorkbench` | A workbench: use it to open the upgrade screen (upgrades, crafting, salvage). |

### Data assets to create

| Class | |
|---|---|
| `UCraftRecipe` | A crafting recipe at a workbench: materials in, items out (ammo, batteries, bandages...). |
| `UUpgradeDefinition` | An upgrade: a short tree of ranks for one piece of gear ("Flashlight battery", "Pistol magazine"). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UUpgradeSubsystem` | The player side's upgrades: installed ranks, jobs in progress, schematics learned. |

### Widgets

| Class | |
|---|---|
| `UUpgradeWorkbenchWidget` | The workbench screen. |

### Project Settings pages

| Class | |
|---|---|
| `UUpgradeSettings` | Project Settings > Game > Upgrades. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Upgrades.Done.Crafted`, `Upgrades.Done.Installed`, `Upgrades.Done.Salvaged`, `Upgrades.Done.Started`, `Upgrades.Money`, `Upgrades.Reason.CannotSalvage`, `Upgrades.Reason.Installing`, `Upgrades.Reason.Maxed`, `Upgrades.Reason.Missing`, `Upgrades.Reason.NoRoom`, `Upgrades.Reason.PaymentFailed`, `Upgrades.Reason.Requires`, `Upgrades.Reason.Schematic`, `Upgrades.Reason.Station`, `Upgrades.Reason.Unavailable`, `Upgrades.Reason.WorkshopBusy`, `Upgrades.Screen.Close`, `Upgrades.Screen.Crafting`, `Upgrades.Screen.Empty`, `Upgrades.Screen.Hint`, `Upgrades.Screen.HintPad`, `Upgrades.Screen.Hours`, `Upgrades.Screen.Money`, `Upgrades.Screen.Salvage`, `Upgrades.Screen.SalvageLine`, `Upgrades.Screen.Title`, `Upgrades.Screen.Upgrades`, `Upgrades.Workbench.DefaultName`, `Upgrades.Workbench.Prompt`

### Gameplay tags it defines

`Event.Upgrade.Completed`, `Event.Upgrade.Crafted`, `Event.Upgrade.Purchased`, `Event.Upgrade.Salvaged`, `Event.Upgrade.SchematicLearned`, `Event.Upgrade.WorkbenchClosed`, `Event.Upgrade.WorkbenchOpened`, `Item.Material`, `Recipe`, `Schematic`, `Stat`, `Upgrade`, `Upgrade.Station.Workbench`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.MemberDown`, `Event.Ending.Begins`, `Event.Knowledge.Learned`, `Event.Player.KnockedOut`

### Console commands

`upgrade.finish`, `upgrade.give`, `upgrade.learn`, `upgrade.list`, `upgrade.reset`

<!-- END GENERATED -->
