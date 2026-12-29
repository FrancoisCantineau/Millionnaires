# PlayerHUDStoryBridge

One line at the top of the HUD when a fragment joins the file ("Added to the file") or completes a question ("Everything is there").

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/PlayerHUDStoryBridge`, `Plugins/GameplayCore`, `Plugins/StoryArchive`, `Plugins/SaveFramework`, `Plugins/PlayerHUD`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UPlayerHUDStoryBridge` | PROJECT GLUE: a line on the HUD when a fragment joins the file, and when a question can be answered. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`HUD.Story.Found`, `HUD.Story.Ready`

<!-- END GENERATED -->
