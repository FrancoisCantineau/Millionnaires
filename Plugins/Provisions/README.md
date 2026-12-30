# Provisions

What feeding a group costs: food that spoils (cold or warm), portions chosen by whoever commands, shared hunger rising with short meals. It owns no stock and no crew: a bridge asks it for the losses and tells it how much of a full ration people had.

## Use it

1. *Project Settings > Provisions*: spoil rules, cold zones, portions, hunger.
2. Report each day of meals (`ReportDay`) and read the hunger back (0 to 1, stages Fed, Hungry, Starving).
3. See `ProvisionsDispatchBridge` for a complete example.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Provisions`, `Plugins/SaveFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UProvisionsSubsystem` | What it costs to feed a group of people. |

### Project Settings pages

| Class | |
|---|---|
| `UProvisionsSettings` | Project Settings > Game > Provisions. |

### Gameplay tags it defines

`Event.Provisions.ColdLost`, `Event.Provisions.CrewFed`, `Event.Provisions.CrewHungry`, `Event.Provisions.CrewStarving`, `Event.Provisions.RationsChanged`, `Event.Provisions.Spoiled`

### Console commands

`food.hunger`, `food.rations`, `food.spoil`, `food.status`

<!-- END GENERATED -->
