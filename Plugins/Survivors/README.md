# Survivors

Barricaded survivors you talk to through an intercom or a door. They offer deals (bring an item, wait for something to happen) against rewards (items or money, knowledge such as a door code, opening their hideout, any bus event). Trust grows with each deal and opens their door. Dishonest ones break promises: fake goods, false information. Saved, data-driven, talks through the event bus.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/Survivors`, `Plugins/SaveFramework`, `Plugins/InventorySystem`, `Plugins/InteractionContracts`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `USurvivorComponent` | Makes any actor a barricaded survivor. |

### Actors to place or subclass

| Class | |
|---|---|
| `ASurvivorIntercom` | The intercom (or the door to knock on) of a survivor's hideout: talking here talks to the survivor inside, its voice comes out of here. |

### Data assets to create

| Class | |
|---|---|
| `USurvivorDefinition` | A survivor as data: who it is, how honest, its deals in order and what it says. |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `USurvivorsSubsystem` | Every survivor's state (saved, global record "Survivors") and the survivors loaded now. |

### Game texts

Player-facing texts default to English. Replace any of them in Project Settings > Game > Game Texts (`[/Script/GameplayCore.GameTextSettings]` in DefaultGame.ini), keeping the `{0}` arguments:

`Survivors.NoAnswer`, `Survivors.Prompt.Deal`, `Survivors.Prompt.Intercom`, `Survivors.Prompt.IntercomDead`, `Survivors.Prompt.Knock`, `Survivors.Prompt.Talk`

### Gameplay tags it defines

`Event.Survivor.Answered`, `Event.Survivor.DealDone`, `Event.Survivor.DealOffered`, `Event.Survivor.DoorOpened`, `Event.Survivor.Met`, `Event.Survivor.NoAnswer`, `Event.Survivor.StateChanged`, `Survivor.Promise.Broken`, `Survivor.Promise.Kept`

### Event bus tags it reacts to or sends by name

Soft links: looked up at runtime, harmless if the other plugin is absent. Most are settings you can change.

`Event.Intercom.Broadcast`, `Event.Knowledge.Learned`

### Console commands

`survivors.list`, `survivors.reset`, `survivors.trust`

<!-- END GENERATED -->
