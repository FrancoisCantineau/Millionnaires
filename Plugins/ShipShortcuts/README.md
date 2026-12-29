# ShipShortcuts

Shortcuts opened once and kept (SaveFramework, global record "Shortcuts").

- Ready-made actors: `Shortcut Door` (barred on one side), `Shortcut Ladder` (dropped from above), `Shortcut Debris`
  (cleared piece by piece, half-done work is kept). Any other actor: add a `Shortcut` component, and a `Shortcut Handle`
  component for the player to aim at.
- The player spots a shortcut by coming close with it in view, or by trying it from the wrong side.
- A `ShortcutNetworkDefinition` (Project Settings > Game > Shortcuts) lists the shortcuts and the ordinary ways between
  the zones: `GetTravel` and `GetRoundTripRatio` say how far a zone is now.
- Everything else (maps, terminals, crew, repairs, radio) is in bridges, each one can be disabled.

Console: `shortcut.list`, `shortcut.open <tag|all>`, `shortcut.spot <tag|all>`, `shortcut.block <tag|all>`,
`shortcut.unblock <tag|all>`, `shortcut.way [zone]`, `shortcut.reset`. In Millionnaires: `Docs/Raccourcis/README.md`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Game layer (Millionnaires-specific, reusable as an example)  
**Copy into another project:** `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UShortcutComponent` | Makes an actor a shortcut that is opened once and stays open (saved). |
| `UShortcutHandleComponent` | What the player aims at to open a shortcut: an invisible box over a bolt, a ladder's catch, a pile of debris. |

### Actors to place or subclass

| Class | |
|---|---|
| `AShortcutActor` | Base of the ready-made shortcuts: the shortcut, the handle the player aims at, and a movement from shut (0) to open (1) that plays when it opens and is skipped when it was already open. |
| `AShortcutDebris` | Something that fills a duct or a corridor, cleared piece by piece: rubble, crates, collapsed panels. |
| `AShortcutDoor` | A door barred on one side: lift the bar from the front (red arrow), and it stays open for good. |
| `AShortcutLadder` | A folding ladder held up on the upper floor: release it from above and it drops with a crash the creatures hear, then stays down for good. |

### Data assets to create

| Class | |
|---|---|
| `UShortcutNetworkDefinition` | The shortcuts of a game and the ordinary ways between its zones: enough to say how far a zone is, with and without what the player opened. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShortcutSubsystem` | The memory of the shortcuts, for the whole game and in the save (SaveFramework, global record "Shortcuts"): which ones the player spotted, opened, how far the work on them went. |

### Project Settings pages

| Class | |
|---|---|
| `UShortcutSettings` | Project Settings > Game > Shortcuts. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Shortcut.Prompt.FromAbove`, `Shortcut.Prompt.FromBelow`, `Shortcut.Prompt.Open`, `Shortcut.Prompt.OtherSide`, `Shortcut.Prompt.Resume`, `Shortcut.Prompt.Stop`

### Gameplay tags it defines

`Event.Shortcut.Spotted`, `Event.Shortcut.StepDone`, `Event.Shortcut.UnlockRequested`, `Event.Shortcut.Unlocked`, `Event.Shortcut.WrongSide`

### Console commands

`shortcut.block`, `shortcut.list`, `shortcut.open`, `shortcut.reset`, `shortcut.spot`, `shortcut.unblock`, `shortcut.way`

<!-- END GENERATED -->
