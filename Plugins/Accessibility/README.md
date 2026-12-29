# Accessibility

What a player may need to play at all, and can be dropped into any game:

- **Colours**: the engine's own correction for the three colour vision deficiencies, with its strength.
- **Camera shake**: from 100 % to none. Works on every shake of the engine, whoever starts it, without touching it.
- **Flashes**: `PlayerComfort` (GameplayCore) tells every plugin that makes light flash how much of it to keep. Yours too: `PlayerComfort::SoftenFlash(Value, Steady)`.
- **Press once instead of holding**: the actions listed in the settings. The router calls `ForwardedInput::Pass`; the feature still believes the key is held. A feature
  that stops by itself (out of breath, out of fuel) calls `ForwardedInput::NotifyHoldEnded`.
- **Sounds written on screen**: which ones, from bus events or from `USoundCueSubsystem::ReportSound`, with an arrow and a sign for the dangers.

The choices are kept in `GameUserSettings.ini`. No menu here: call `UAccessibilitySubsystem`, or enable `PauseMenuAccessibilityBridge`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Accessibility`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAccessibilitySubsystem` | Applies what the player chose (UAccessibilityPreferences) and saves it: colours, camera shakes, flashes, keys pressed once instead of held. |
| `USoundCueSubsystem` | Writes on screen the sounds a deaf or hard of hearing player would miss: what it is, and an arrow. |

### Widgets

| Class | |
|---|---|
| `USoundCueWidget` | Draws the sounds written on screen, on the left at mid-height. |

### Project Settings pages

| Class | |
|---|---|
| `UAccessibilitySettings` | What the game offers. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Accessibility.Cue.Above`, `Accessibility.Cue.Below`, `Accessibility.Example.Alert`, `Accessibility.Example.Ambient`, `Accessibility.Example.Danger`

### Console commands

`access.cue`, `access.status`

<!-- END GENERATED -->
