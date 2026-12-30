# OrganicGrowthShipWorldBridge

The growth and the ship act on each other.

- **Incidents change the growth** of their zone (Project Settings > Organic Growth: Ship > Incident Rules): a power cut speeds it up (x1.5: dark, warm, no air scrubbing), a fire stops it and burns 0.15 of it, a hull breach chills it (x0.4). Rules can also seed growth when an incident starts.
- **The growth damages the ship**: a zone that reaches a Damage Rule's stage gets an `Incident.Growth` (Overgrown: its lights, minor; Consumed: lights, doors and power, major). Lamps, doors, speakers, the dashboard and the deck map react like to any incident. Repairing it works for `RepairHoldHours` game hours, then the growth chokes the zone again; burning the growth back under the stage ends it for good.
- Ship World's zone neighbours (Project Settings > Ship World > Zones) become growth links.

Disable it and the growth and the ship ignore each other.

<!-- BEGIN GENERATED -->

## Reference (generated from the code)

**Kind:** Bridge (glue between two plugins: disable it and they stop talking)  
**Copy into another project:** `Plugins/OrganicGrowthShipWorldBridge`, `Plugins/GameplayCore`, `Plugins/ShipWorld`, `Plugins/InteractionContracts`, `Plugins/SaveFramework`, `Plugins/OrganicGrowth`  
**Engine plugins:** EnhancedInput, Niagara  
Then enable it in the `.uproject` (or Edit > Plugins). Native gameplay tags register themselves: nothing to add to the tag tables.

### Subsystems (start by themselves)

| Class | |
|---|---|
| `UOrganicGrowthShipWorldBridge` | PROJECT GLUE between OrganicGrowth and ShipWorld. |

### Project Settings pages

| Class | |
|---|---|
| `UOrganicGrowthShipWorldSettings` | Project Settings > Game > Organic Growth: Ship. |

### Gameplay tags it defines

`Incident.Fire`, `Incident.Growth`, `Incident.HullBreach`

<!-- END GENERATED -->
