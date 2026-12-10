# InputChallenge

Quick-time input challenges (spam, hold, sequence) with time limit, progress events and widget, driven by forwarded input tags.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/InputChallenge`, `Plugins/GameplayCore`, `Plugins/InputGlyphCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInputChallengeComponent` | Runs quick-time input challenges (spam, hold, sequence) on its owner, with a time limit, and reports success or failure. |

### Data assets to create

| Class | |
|---|---|
| `UInputChallengeDefinition` | One quick-time challenge: type (spam, hold, sequence), expected inputs, count, time limit, hold time, slow motion, widget. |

### Widgets

| Class | |
|---|---|
| `UInputChallengeWidget` | Base widget of a running input challenge: glyph of the expected input, timer and progress, success and failure. |

<!-- END GENERATED -->
