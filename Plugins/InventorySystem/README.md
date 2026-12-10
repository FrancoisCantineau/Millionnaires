# InventorySystem

Reusable item inventory: unique and stackable items, slot management, save contract. No UI, no dependency on any other system.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/InventorySystem`  
**Engine plugins:** none  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UInventoryComponent` | Holds a FIXED number of item slots (NumSlots) — empty slots stay in the array so a grid UI can render them (rather than only knowing about occupied slots). |
| `URestrictedInventoryComponent` | An inventory that only accepts items matching a category filter (via UItemDefinition::Categories) — e.g. |

### Actors to place or subclass

| Class | |
|---|---|
| `AItemContainer` | A world container — locker, drawer, chest, anything the player opens to store/retrieve items. |

### Data assets to create

| Class | |
|---|---|
| `UItemDefinition` | Defines a kind of item — author these as assets, reference them everywhere (inventory slots, shop listings, pickups). |

### Widgets

| Class | |
|---|---|
| `UContainerSlotWidgetBase` | One row in a container's item list. |
| `UContainerWidgetBase` | The container's item list — owns which slot is currently highlighted (navigation state lives here, not on the container Actor). |

### Blueprint function libraries

| Class | |
|---|---|
| `UInventoryFunctionLibrary` | Blueprint helpers around inventories: find the inventory of an actor, count, add, remove and move items. |

<!-- END GENERATED -->
