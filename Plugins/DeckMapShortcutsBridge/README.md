# DeckMapShortcutsBridge

Shows the shortcuts on every deck map, through the `Map Links` of the shortcut network.

- Shut (or something in the way): the route avoids the link.
- Open: the route takes it both ways, even if the plan says it opens from one side.
- Spotted but still shut: a marker (kind `Shortcut`) with its name and how to open it, where the actor stands,
  else in the zone it opens from. Nothing marks a shortcut the player has not spotted.

Game text: `DeckMapShortcuts.Blocked`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DeckMapShortcutsBridge`, `Plugins/GameplayCore`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/DeckMap`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDeckMapShortcutsBridge` | PROJECT GLUE between ShipShortcuts and DeckMap, through the Map Links of the shortcut network: - shut, or something in the way: the route avoids the link; - open: the route takes it both ways, even if the plan says it... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`DeckMapShortcuts.Blocked`

<!-- END GENERATED -->
