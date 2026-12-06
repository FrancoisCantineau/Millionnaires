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
}
