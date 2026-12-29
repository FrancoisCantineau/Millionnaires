# DispatchShortcutsBridge

The crew uses what the player opened.

- Every zone of the shortcut network gets a travel time multiplier (source "Shortcuts"): the round trip from the
  home zone with what is open now, over the usual one. Between two faster ways (metro, shortcuts) a team takes the best.
- A team setting off through a shortcut says so on the radio.
- A team back from a successful mission may point out one shortcut of that zone the player did not know.

Settings: `DefaultGame.ini`, `[/Script/DispatchShortcutsBridge.DispatchShortcutsBridge]`. Game texts:
`DispatchShortcuts.Radio.Way` ({Agent}, {Shortcut}), `DispatchShortcuts.Radio.Found` ({Agent}, {Shortcut}, {Hint}),
`DispatchShortcuts.Log.Open` ({Shortcut}).

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchShortcutsBridge`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/SaveFramework`, `Plugins/Dispatch`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchShortcutsBridge` | PROJECT GLUE between ShipShortcuts and the Dispatch: the crew uses what the player opened. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DispatchShortcuts.Log.Open`, `DispatchShortcuts.Radio.Found`, `DispatchShortcuts.Radio.Way`

<!-- END GENERATED -->
