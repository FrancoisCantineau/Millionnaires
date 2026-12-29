#include "CampaignEffect_Incident.h"

#include "Engine/World.h"
#include "Map/Events/IncidentManager.h"

void UCampaignEffect_StartIncident::Apply(UWorld& InWorld) const
{
	UIncidentManager* Incidents = UIncidentManager::Get(&InWorld);
	UIncidentDefinition* Definition = Incident.LoadSynchronous();
	if (Incidents && Definition && !Incidents->HasActiveIncident(Definition->IncidentTag, Zone))
	{
		Incidents->TriggerIncidentFromDefinition(Definition, Zone);
	}
}

void UCampaignEffect_EndIncidents::Apply(UWorld& InWorld) const
{
	UIncidentManager* Incidents = UIncidentManager::Get(&InWorld);
	if (Incidents && IncidentTag.IsValid())
	{
		Incidents->ResolveIncidentsMatching(IncidentTag, Zone, true);
	}
}
