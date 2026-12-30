# InputGlyphCore

Input glyphs: key icon sets, icon provider registry, glyph widget and the icon subsystem that shows the right icon for a key or an input action.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/InputGlyphCore`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Data assets to create

| Class | |
|---|---|
| `UKeyIconSet` | DataAsset that maps inputs to UI icons |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UIconSubsystem` | Game instance subsystem that answers icon requests (IIconProvider) from a KeyIconSet: the icon of a key, or of the first key mapped to an input action for the local player. |

### Widgets

| Class | |
|---|---|
| `UInputGlyphWidget` | Shows the icon of an input action's key, with a fill progress and success / failure feedback. |

<!-- END GENERATED -->
