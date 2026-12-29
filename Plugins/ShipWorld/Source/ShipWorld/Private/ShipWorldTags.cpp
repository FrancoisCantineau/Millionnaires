#include "ShipWorldTags.h"

namespace ShipWorldTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Power, "Incident.Power", "Power cut incident (lights, speakers, metro, doors of a zone).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Power, "Incident.AffectsSystem.Power", "Power cut: speakers and powered devices stop.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Light, "Incident.AffectsSystem.Light", "The incident turns the zone's lights off.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Transit, "Incident.AffectsSystem.Transit", "The incident stops the metro of the zone.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_AffectsSystem_Door, "Incident.AffectsSystem.Door", "The incident locks the zone's powered doors.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Severity_Minor, "Incident.Severity.Minor", "A nuisance, nothing urgent.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Severity_Major, "Incident.Severity.Major", "A real problem: someone must go.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Incident_Severity_Critical, "Incident.Severity.Critical", "The zone is being lost.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Incident_Triggered, "Event.Incident.Triggered", "An incident started (tag, zone, severity in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Incident_Escalated, "Event.Incident.Escalated", "An incident got worse.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Incident_Resolved, "Event.Incident.Resolved", "An incident was resolved.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Incident_Query, "Event.Incident.Query", "Request: publish Event.Incident.Active for every running incident.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Incident_Active, "Event.Incident.Active", "An incident is running (answer to Query, or save restored). Same context as Triggered.");
}
