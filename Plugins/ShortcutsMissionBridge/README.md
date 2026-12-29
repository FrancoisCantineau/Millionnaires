# ShortcutsMissionBridge

Adds one or two lines to each mission of the dashboard that has a Linked Zone (`SetMissionNote`, source "Shortcuts"):
how far it is in plain words, the open shortcut that gets there faster, or the shut one the player knows that would.
The distance goes once the player has left: the HUD shows these lines too.
Never a number of minutes, never a shortcut the player has not spotted. Game texts: `ShortcutsMission.*`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/ShortcutsMissionBridge`, `Plugins/GameplayCore`, `Plugins/ShipMission`, `Plugins/ShipShortcuts`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShortcutsMissionBridge` | PROJECT GLUE between ShipShortcuts and ShipMission: each mission of the dashboard with a Linked Zone says how far it is, in plain words, with the shortcuts open now; and which shut one, among those the player knows, w... |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`ShortcutsMission.Far`, `ShortcutsMission.Near`, `ShortcutsMission.Shut`, `ShortcutsMission.Through`, `ShortcutsMission.VeryFar`

<!-- END GENERATED -->
