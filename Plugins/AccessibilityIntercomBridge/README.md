# AccessibilityIntercomBridge

A ringing console is written on screen while it rings, with an arrow to the console (never to the caller). Sound of the rule: `intercom_ring`.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/AccessibilityIntercomBridge`, `Plugins/Intercom`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`, `Plugins/Accessibility`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UAccessibilityIntercomBridge` | Tells the sounds written on screen that a console rings (sound "intercom_ring"), as long as it does. |

<!-- END GENERATED -->
