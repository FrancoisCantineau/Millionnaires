# GameplayOrchestrator

Data-driven scripting: gameplay events (conditions + actions) reacting to the event bus, one-shot tracking, world state. Quests, dialogues and saves plug in through bridge plugins.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Reusable  
**Copy into another project:** `Plugins/GameplayOrchestrator`, `Plugins/GameplayCore`  
**Engine plugins:** EnhancedInput  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Components to add (in Blueprint, on the actor that needs them)

| Class | |
|---|---|
| `UGameplayEventRegistryComponent` | Place on a level actor, to save a UGameplayEventRegistry, to the global UGameplayEventSubsystem. |
| `UGameplayOrchestratorComponent` | Generic component to place on actors (door, lamp, lever, trigger box,...). |

### Data assets to create

| Class | |
|---|---|
| `UGameplayEventDefinition` | Describes ONE gameplay event config : "whenever this EventTag arrives and these conditions are validated, launch this sequence." |
| `UGameplayEventRegistry` | Regroup a lot of GameplayEventDefinition, belonging to the same level/chapter (DA_HangarEvent contains Event_BossReveal, Event_LightsOut, Event_TrainArrival). |

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UGameplayEventSubsystem` | Chef d'orchestre du système d'events globaux. |
| `UGameplayWorldStateSubsystem` | Source de vérité unique pour l'état persistant du MONDE (portes, lampes, leviers, flags de mission...), découplée de l'existence en mémoire des Actors. |

### Interfaces to implement

| Class | |
|---|---|
| `IStatefulActor` | Implémentée par tout Actor dont l'état doit être piloté par le WorldStateSubsystem (portes, lampes, leviers...). |

<!-- END GENERATED -->
