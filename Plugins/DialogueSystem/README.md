# DialogueSystem

Data-driven dialogue plugin: linear and branching conversations, subtitles, and voice lines. Decoupled from UI/audio playback by design.

The radio (`UCommsSubsystem`) shows its subtitles by itself, in a plain native widget: Project Settings > Game > Radio Subtitles (size, margins, own widget class, or off). Other voices add a line with `UCommsSubtitleSubsystem::ShowLine`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/DialogueSystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UDialogueComponent` | Runs a UDialogueDataAsset. |

### Data assets to create

| Class | |
|---|---|
| `UDialogueDataAsset` | A complete dialogue: a set of nodes plus which one to start at. |
| `UDialogueSpeaker` | A reusable character identity for dialogue lines — author a character's name/portrait/color once, reference it from every line instead of retyping the name across dozens of lines. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UCommsSubsystem` | The radio: one message at a time, by priority, so crew calls, mission voice lines and ship announcements never talk over each other. |
| `UCommsSubtitleSubsystem` | Shows the subtitles of the radio (UCommsSubsystem) by itself. |

### Widgets

| Class | |
|---|---|
| `UCommsSubtitleWidget` | Subtitles at the bottom of the screen. |
| `UDialogueChoiceButtonBase` | Base for a single choice button, spawned automatically by UDialogueWidgetBase — one instance per available choice. |
| `UDialogueWidgetBase` | Base class for a widget UDialogueComponent creates/updates/destroys automatically (opt-in — only used if you assign a subclass to UDialogueComponent::WidgetClass). |

### Project Settings pages

| Class | |
|---|---|
| `UCommsSubtitleSettings` | Project Settings > Game > Radio Subtitles. |

### Gameplay tags it defines

`Event.Comms.Ended`, `Event.Comms.Started`

<!-- END GENERATED -->
