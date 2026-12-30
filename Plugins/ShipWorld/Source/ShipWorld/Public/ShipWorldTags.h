#pragma once

#include "NativeGameplayTags.h"

/**
 * Tags owned by ShipWorld, declared natively so the plugin works without editing the
 * project's tag list. The project ini may list them too (same names, no conflict).
 */
namespace ShipWorldTags
{
	/** Generic power cut incident (lights, speakers, metro, doors of a zone). */
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_Power);

	/** Systems an incident affects (FShipIncident::AffectedSystems). */
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Power);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Light);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Transit);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Door);

	/** Severity of an incident, added to the event bus context (AdditionalTags). */
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_Severity_Minor);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_Severity_Major);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_Severity_Critical);

	/** Published on the gameplay event bus by UIncidentManager. Subscribe to Event.Incident with child tags for all. */
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Incident_Triggered);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Incident_Escalated);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Incident_Resolved);

	/**
	 * For systems that follow incidents by the bus alone. Broadcast Query (when a level starts, an actor
	 * spawns): the manager answers at once with one Active per running incident, same context as Triggered.
	 * Active is also published after a save is restored. It is a state, not news: no sound, no tension.
	 */
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Incident_Query);
	SHIPWORLD_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Incident_Active);
}
