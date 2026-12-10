#pragma once

#include "NativeGameplayTags.h"

/** Incident vocabulary for gravity, owned by the bridge (ShipWorld does not know gravity). */
namespace ZeroGravityShipWorldTags
{
	/** A failing gravity generator. Repaired by a Gravity Generator Panel or a mission linked to it. */
	ZEROGRAVITYSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_Gravity);

	/** The incident reaches the artificial gravity: put it in AffectedSystems (or add it in an
	 *  escalation step: a power cut that gets critical can take the gravity with it). */
	ZEROGRAVITYSHIPWORLDBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Incident_AffectsSystem_Gravity);
}
