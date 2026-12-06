#include "ShipWorldTags.h"

namespace ShipWorldTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Power, "Incident.Power", "Power cut incident (lights, speakers, metro, doors of a zone).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Power, "Incident.AffectsSystem.Power", "Power cut: speakers and powered devices stop.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Light, "Incident.AffectsSystem.Light", "The incident turns the zone's lights off.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Transit, "Incident.AffectsSystem.Transit", "The incident stops the metro of the zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Door, "Incident.AffectsSystem.Door", "The incident locks the zone's powered doors.");
}
