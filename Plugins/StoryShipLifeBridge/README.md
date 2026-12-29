# StoryShipLifeBridge

Every `Readable Document` opens on the page of the story reader instead of debug text; used again, it is put down. `Story Document` is
one whose title, author, text and knowledge come from the story archive: set `Fragment Id` and a mesh.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/StoryShipLifeBridge`, `Plugins/GameplayCore`, `Plugins/InteractionContracts`, `Plugins/ShipLife`, `Plugins/SaveFramework`, `Plugins/StoryArchive`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `AStoryDocument` | A note, an object or a recorder of the story, placed in the level: set Fragment Id and a mesh, its words come from the story archive (Project Settings > Game > Story Archive). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UStoryShipLifeBridge` | PROJECT GLUE: any Readable Document opens on the page of the story reader. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Story.Page.Footer`, `Story.Prompt.Listen`, `Story.Prompt.PutDown`, `Story.Prompt.Read`

<!-- END GENERATED -->
