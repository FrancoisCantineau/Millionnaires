# StoryArchive

A story told in fragments, all of it data (`UStoryArchiveAsset`): notes, terminal files, things noticed when something happens,
announcements. Each fragment helps to answer some questions (threads) and points to others, whose lead shows before they are found.
When enough of a question is found, the player puts it together: the game never does it alone.

- **Found** when something with the id of a fragment is read (bus events listed in the settings, their `Name` is the id), when its
  trigger event comes with its tags, or with `UStorySubsystem::FindFragment`.
- **Reader** (`UStoryReaderSubsystem`): one page on screen, the game goes on. It closes when the reader walks off, on chosen events, or
  after the time to read it when it opened by itself. `UStoryPageWidget` can be drawn by a Widget Blueprint.
- **Bus**: `Event.Story.FragmentFound` (Name = id, tags = threads), `Event.Story.Deduced` (tag = thread).
- Threads are tags under `Story.Thread`, declared by the game.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/StoryArchive`, `Plugins/GameplayCore`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UStoryArchiveAsset` | The whole story, as data. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStoryReaderSubsystem` | Shows one page at a time over the game. |
| `UStorySubsystem` | What the player knows of the story (global save record "Story"). |

### Widgets

| Class | |
|---|---|
| `UStoryPageWidget` | The page on screen. |

### Project Settings pages

| Class | |
|---|---|
| `UStoryArchiveSettings` | Project Settings > Game > Story Archive. |

### Gameplay tags it defines

`Event.Story`, `Event.Story.Deduced`, `Event.Story.FragmentFound`, `Story.Thread`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Knowledge.Learned`

### Console commands

`story.deduce`, `story.find`, `story.reset`, `story.status`

<!-- END GENERATED -->
