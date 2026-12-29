#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of ShipLife.
 *  - Event.ShipLife.Triggered  an event played (Sender = marker or null, Location = where,
 *                              Payload = the UShipLifeEventDefinition). Atmosphere can add tension.
 *  - Event.Document.Read       a document / audio log opened (Sender = the document,
 *                              AdditionalTags = what it teaches)
 * Published when a document teaches something: Event.Knowledge.Learned (AccessControl learns
 * codes from its AdditionalTags), looked up at runtime.
 * Listened to (looked up at runtime, all optional) to keep the ship's state tags up to date:
 * Event.Atmosphere.TensionChanged (band in AdditionalTags), Event.Atmosphere.Peak / BuildUp /
 * Lull (phase), Event.Incident.Triggered / Escalated / Active / Resolved (incident, zone, severity, systems).
 *
 * Marker kinds (examples, add your own under ShipLife.Marker).
 */
namespace ShipLifeTags
{
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_ShipLife_Triggered);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Document_Read);

	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Phone);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Elevator);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Vent);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Hull);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Pipe);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Cabin);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Screen);
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_Marker_Music);

	/** State tags ShipLife sets itself. */
	SHIPLIFE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShipLife_State);
}
