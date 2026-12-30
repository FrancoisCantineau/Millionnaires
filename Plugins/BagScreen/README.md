# BagScreen

The screen of what the player carries, in C++, for mouse, keyboard and gamepad: every inventory of the pawn, the room left, a description, and what can be done with each thing. The clock goes on meanwhile. It only shows: bridges bring the actions (use, take in hand, put down) and other things carried (weapons).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/BagScreen`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UBagInputComponent` | Hears the key of the bag (Action.Inventory.Open). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UBagScreenSubsystem` | The bag of the local player: opens and closes its screen, lists what the pawn carries, runs the actions. |

### Widgets

| Class | |
|---|---|
| `UBagScreenWidget` | Draws the bag and handles the mouse, the keyboard and the gamepad itself: up and down choose the thing, left and right what to do with it. |

### Project Settings pages

| Class | |
|---|---|
| `UBagScreenSettings` | Project Settings > Game > Bag Screen. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Bag.Empty`, `Bag.Hint`, `Bag.Hint.Pad`, `Bag.Quantity`, `Bag.Room`, `Bag.Title`

### Gameplay tags it defines

`Action.Inventory.Open`, `Event.Bag.Closed`, `Event.Bag.Opened`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.MemberDown`, `Event.Ending.Begins`, `Event.Player.KnockedOut`, `Event.Remote.Linked`

### Console commands

`bag.list`, `bag.open`

<!-- END GENERATED -->
