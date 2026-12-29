# PlayerHUD

A sober on-screen display for the player's body and gear, drawn entirely in C++ (no Blueprint to edit). It knows no other plugin: bridges feed it.

## How it behaves

- Each element comes up when it changes, then fades. What is urgent stays. The check key (V, D-pad up) shows everything for a few seconds.
- No bar for what is fine, no countdown, no number the character could not know.
- It goes away with the mouse cursor, at a terminal, away from the player's body (a camera, a drone).

## Feeding it

Derive from `UPlayerHUDProvider` and override `GatherHUD(HUD, Pawn)`: call `SetGauge`, `SetWeapon`, `SetObjective`, `SetPrompt`, `SetProgress`, `SetRadioLog` with what is true now. What is not given again disappears. From a Blueprint: bind `OnGatherHUD`. Outside of a gathering: `ShowNotice`, `NotifyHurt`, `SetHidden`, `ShowEverything`.

## What the player can choose

`SetHUDShown`, `SetElementMode` (auto, always, never), `SetHUDScale`, `SetHUDOpacity`, `SetTextBackground`: saved with the player's own settings, ready for an options menu. Element names: the gauge ids given by the bridges (Health, Hunger, Flashlight), Weapon, Objective, Prompt, Notices, Radio, Hurt.

Another look: derive a Widget Blueprint from `UPlayerHUDWidget`, override `RefreshContent` and `RefreshOpacity`, choose it in Project Settings > Game > Player HUD.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/PlayerHUD`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerHUDSubsystem` | What the local player reads on screen, and when. |

### Widgets

| Class | |
|---|---|
| `UPlayerHUDWidget` | Draws what UPlayerHUDSubsystem knows. |

### Project Settings pages

| Class | |
|---|---|
| `UPlayerHUDSettings` | Project Settings > Game > Player HUD: what the game decides. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Objective.Done`, `HUD.Radio.Title`

### Console commands

`hud.demo`, `hud.element`, `hud.hurt`, `hud.opacity`, `hud.plates`, `hud.reset`, `hud.scale`, `hud.show`, `hud.status`

<!-- END GENERATED -->
