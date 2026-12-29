# DayNightCycleSystem

Day/night cycle driven by DaySequence.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/DayNightCycleSystem`, `Plugins/GameplayCore`  
**Engine plugins:** DaySequence, EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Widgets

| Class | |
|---|---|
| `UDayNightWidget` | UDayNightWidget - widget for displaying the current time of day and day number - updates based on a DaySequenceActor in the level |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DayNight.Day`

<!-- END GENERATED -->
