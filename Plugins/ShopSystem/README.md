# ShopSystem

Money and automated shops. Currency is an item (Currency fragment: value per unit), so it is looted, stored and saved like any item. AShopKiosk is a glass display case: look at an item behind the glass to buy it, a jointed robotic arm (procedural two-bone IK) takes it and drops it in the delivery hatch. Stock is saved; kiosks can buy valuables back and go dark when their zone loses power.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/ShopSystem`, `Plugins/SaveFramework`, `Plugins/InteractionContracts`, `Plugins/InventorySystem`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UShopHatchComponent` | The delivery hatch: take what the arm dropped. |
| `UShopSlotComponent` | The invisible box around one item of the display case. |

### Actors to place or subclass

| Class | |
|---|---|
| `AShopKiosk` | An automated shop of the liner, still running among the dead: a glass display case with the items on shelves and a jointed robotic arm behind them. |

### Data assets to create

| Class | |
|---|---|
| `UShopCatalog` | What a kiosk sells, at which price. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UShopSubsystem` | Remembers every kiosk's stock and hatch. |

### Blueprint function libraries

| Class | |
|---|---|
| `UWalletLibrary` | Money helpers over the actor's inventories (every item with a Currency fragment of the given currency counts). |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Shop.BodyBalance`, `Shop.BodyNoPower`, `Shop.BodySell`, `Shop.DefaultKioskName`, `Shop.HatchTake`, `Shop.HatchTakeMany`, `Shop.IdleLine.`, `Shop.RefuseBusy`, `Shop.RefuseHatch`, `Shop.RefuseInvalid`, `Shop.RefuseMoney`, `Shop.RefuseNoPower`, `Shop.RefuseStock`, `Shop.ScreenDelivering`, `Shop.ScreenReady`, `Shop.ScreenSelected`, `Shop.ScreenSold`, `Shop.SlotBusy`, `Shop.SlotBuy`, `Shop.SlotConfirm`, `Shop.SlotEmpty`, `Shop.SlotHatchFull`, `Shop.SlotNoPower`, `Shop.SlotStock`

### Gameplay tags it defines

`Currency.Credits`, `Event.Shop.Purchased`, `Event.Shop.Sold`, `Item.Valuable`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Incident.Active`, `Event.Incident.Escalated`, `Event.Incident.Query`, `Event.Incident.Resolved`, `Event.Incident.Triggered`

<!-- END GENERATED -->
