# DispatchZoneBridge

Plugs the Dispatch into the ship's zones: missions go to the most logical known zone that still has the resource, the haul is taken from that zone's finite stock, reported creatures raise a zone's danger, lost crew leave a mark. Disable it to run the Dispatch with fixed zones and infinite resources.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/DispatchZoneBridge`, `Plugins/ZoneResources`, `Plugins/SaveFramework`, `Plugins/Dispatch`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UDispatchZoneBridgeSubsystem` | Installs UDispatchZoneResourcesService in the Dispatch when the game instance starts. |

<!-- END GENERATED -->
