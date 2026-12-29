# RemoteDrones

Ready-made machines built on SurfaceCrawler and RemoteOperation (bridge: disable it and the two plugins stay independent).

- **`ASpiderDrone`**: 24 cm body, six procedural legs, walks on floors, walls and ceilings, fits in ducts. Front camera (the feed), lamp, abilities Use, Grab, Lamp, Scan, Lure, Hop. Steps tick (optional sound) and make a faint AI-audible noise (`AActor::MakeNoise`). Without power (battery dead, destroyed) it lets go and falls. 5 min of battery, 35 m radio range, 30 integrity.
- **`ARemoteCart`**: small four-wheel cart driven by sight (no camera by default: tick Has Camera on its Operable component to add one), stays on the floor, takes slopes, falls off ledges, always steers. Headlight and horn (Lure).

Place them where they should dock: they charge there. Both are made of engine shapes; make Blueprint children for real meshes and sounds.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/RemoteDrones`, `Plugins/SurfaceCrawler`, `Plugins/RemoteOperation`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** CableComponent, EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Actors to place or subclass

| Class | |
|---|---|
| `ARemoteCart` | Small remote cart driven by sight: no camera by default (tick Has Camera on its Operable component to give it one), stays on the floor and takes slopes, falls off ledges. |
| `ASpiderDrone` | Remote spider drone: a 24 cm body on six procedural legs that walks on floors, walls and ceilings and fits in ducts. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`RemoteDrones.Cart`, `RemoteDrones.Horn`, `RemoteDrones.Spider`

<!-- END GENERATED -->
