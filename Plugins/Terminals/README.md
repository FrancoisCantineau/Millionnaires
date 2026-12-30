# Terminals

Retro control terminals with a CRT look (amber, green or white phosphor, scanlines, flicker, glow, rolling band, typed-out text) used with the keyboard only. A terminal is a data asset (`UTerminalDefinition`) placed on an `ATerminalActor`:

- **Pages**: a title, a body and entries (open a page, read a document, send a command, a live list filled by a command handler, watch a camera, log in, log out, back, exit). An entry can ask for confirmation, stay hidden until the player knows a knowledge tag, and carry an optional `UTerminalStep` (extension slot for future in-terminal steps; `UTerminalStep_Wait` = progress bar).
- **Documents**: mails, logs and files. Reading one can teach knowledge tags (codes, clues) published on the bus (`Event.Knowledge.Learned` by default).
- **Locks** on a page, a document or an entry: a password, a knowledge tag that gives the password (the player found it in the world: Tab types it), or account rights. Wrong attempts lead to a lockout and an alarm (AI noise). Opened locks are saved.
- **Accounts and badges**: login with user name and password, or with a badge held by the player (credential providers from bridges). Rights open locked pages.
- **Commands**: an entry sends a command tag to the most specific registered `UTerminalCommandHandler` (built-in: lock/unlock/toggle an `ILockableInterface` linked actor, call a function, publish a bus event, learn a tag). Bridges add ship commands. A handler can give a live status shown in the menu.
- **Cameras**: linked actors with a scene capture are shown on screen, Left/Right to switch.
- **Power and signal**: no power = dark screen; bad signal (per source, the worst wins) = garbled text and random signal loss.

Keys: Up/Down select, Enter open, 1-9 quick select, Backspace back, Escape cancel/leave (in PIE, Escape stops the game: use Backspace), Tab types a known code, Y/N (or O) confirm.

Console: `terminal.list`, `terminal.learn <tag>`, `terminal.unlock <lock id>`, `terminal.power <id> 0|1`, `terminal.signal <id> <0..1>`, `terminal.reset`.

All game text keys (Project Settings > Game > Game Texts): `Terminals.AnyKey`, `Terminals.AttemptsLeft`, `Terminals.Back`, `Terminals.Badge`, `Terminals.Date`, `Terminals.Denied`, `Terminals.Done`, `Terminals.EnterCode`, `Terminals.Failed`, `Terminals.Footer.Camera`, `Terminals.Footer.Confirm`, `Terminals.Footer.Document`, `Terminals.Footer.Menu`, `Terminals.Footer.Prompt`, `Terminals.Footer.Step`, `Terminals.From`, `Terminals.Granted`, `Terminals.Guest`, `Terminals.Hint`, `Terminals.KnownCode`, `Terminals.Lock.Locked`, `Terminals.Lock.Unlocked`, `Terminals.Locked`, `Terminals.LockedOut`, `Terminals.LoggedOut`, `Terminals.LoginIncorrect`, `Terminals.LoginTitle`, `Terminals.NoClearance`, `Terminals.NoSignal`, `Terminals.NoSystem`, `Terminals.NotLinked`, `Terminals.Password`, `Terminals.Processing`, `Terminals.Prompt.Use`, `Terminals.Protected`, `Terminals.Rec`, `Terminals.Sent`, `Terminals.SignalLost`, `Terminals.Status.Locked`, `Terminals.Status.Offline`, `Terminals.Status.Unlocked`, `Terminals.Step.Wait`, `Terminals.Unread`, `Terminals.User`, `Terminals.UserName`, `Terminals.Welcome`, `Terminals.YesNo`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Terminals`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/ContextFramework`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ATerminalActor` | A computer terminal placed in the world. |

### Data assets to create

| Class | |
|---|---|
| `UTerminalDefinition` | What a terminal holds: its pages (menus, folders), files, accounts and look. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UTerminalSubsystem` | Shared state of every terminal, for the whole game, saved through SaveFramework (global record "Terminals"): which protected folders / files are open, which files were read, what the player knows, who is logged in whe... |

### Widgets

| Class | |
|---|---|
| `UTerminalScreenWidget` | The screen of a terminal actor: one Terminal View filling it. |
| `UTerminalView` | UMG widget drawing a terminal session with the CRT look (put it in your own screen layout). |

### Project Settings pages

| Class | |
|---|---|
| `UTerminalSettings` | Project Settings > Game > Terminals. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Terminals.Prompt.Use`, `Terminals.Sent`, `Terminals.Step.Wait`

### Gameplay tags it defines

`Event.Terminal`, `Event.Terminal.AccessDenied`, `Event.Terminal.Alarm`, `Event.Terminal.Closed`, `Event.Terminal.Command`, `Event.Terminal.DocumentRead`, `Event.Terminal.LoggedIn`, `Event.Terminal.Opened`, `Event.Terminal.Unlocked`, `Terminal.Command`, `Terminal.Command.CallFunction`, `Terminal.Command.Learn`, `Terminal.Command.Lock`, `Terminal.Command.PublishEvent`, `Terminal.Command.ToggleLock`, `Terminal.Command.Unlock`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Crew.MemberDown`, `Event.Ending.Begins`, `Event.Knowledge.Learned`, `Event.Player.KnockedOut`

### Console commands

`terminal.learn`, `terminal.list`, `terminal.power`, `terminal.reset`, `terminal.signal`, `terminal.unlock`

<!-- END GENERATED -->
