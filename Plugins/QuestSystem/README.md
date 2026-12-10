# QuestSystem

Generic quest system (objectives, tracking). Talks to the rest of the game through the GameplayCore event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/QuestSystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UQuestComponent` | Per-player quest authority. |

### Data assets to create

| Class | |
|---|---|
| `UQuestDefinition` | Static, designer-authored content for a quest. |

### Interfaces to implement

| Class | |
|---|---|
| `IQuestObjectiveOwnerInterface` | Implemented by whatever drives a UQuestObjective's lifecycle (UQuestComponent, added to a player's PlayerState). |

### Widgets

| Class | |
|---|---|
| `UQuestJournalEntryWidget` | One row in the journal - one quest. |
| `UQuestJournalObjectiveEntryWidget` | One row for one objective inside a quest. |
| `UQuestJournalWidget` | Base class for the quest journal UI. |
| `UQuestObjectiveEntryWidget` | Widget representing a single quest objective entry in the quest log. |

### Gameplay tags it defines

`Event.Quest.Completed`, `Event.Quest.Failed`, `Event.Quest.ObjectiveCompleted`, `Event.Quest.Started`

<!-- END GENERATED -->
