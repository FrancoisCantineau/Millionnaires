#include "AtmosphereSettings.h"

UAtmosphereSettings::UAtmosphereSettings()
{
}

namespace
{
	FGameplayTag TagOrDefault(const FGameplayTag& Tag, const TCHAR* DefaultName)
	{
		return Tag.IsValid() ? Tag : FGameplayTag::RequestGameplayTag(FName(DefaultName), /*ErrorIfNotFound*/ false);
	}
}

FGameplayTag UAtmosphereSettings::GetIncidentStartedEvent() const
{
	return TagOrDefault(IncidentStartedEvent, TEXT("Event.Incident.Triggered"));
}

FGameplayTag UAtmosphereSettings::GetIncidentEndedEvent() const
{
	return TagOrDefault(IncidentEndedEvent, TEXT("Event.Incident.Resolved"));
}

FGameplayTagContainer UAtmosphereSettings::GetIncidentUpdatedEvents() const
{
	if (!IncidentUpdatedEvents.IsEmpty())
	{
		return IncidentUpdatedEvents;
	}
	FGameplayTagContainer Defaults;
	for (const TCHAR* Name : { TEXT("Event.Incident.Escalated"), TEXT("Event.Incident.Active") })
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, false);
		if (Tag.IsValid())
		{
			Defaults.AddTag(Tag);
		}
	}
	return Defaults;
}

FGameplayTag UAtmosphereSettings::GetIncidentQueryEvent() const
{
	return TagOrDefault(IncidentQueryEvent, TEXT("Event.Incident.Query"));
}

FGameplayTag UAtmosphereSettings::GetZoneRootTag() const
{
	return TagOrDefault(ZoneRootTag, TEXT("Zone"));
}

FGameplayTagContainer UAtmosphereSettings::GetUnpoweringIncidents() const
{
	if (!UnpoweringIncidents.IsEmpty())
	{
		return UnpoweringIncidents;
	}
	FGameplayTagContainer Defaults;
	const FGameplayTag Power = FGameplayTag::RequestGameplayTag(TEXT("Incident.AffectsSystem.Power"), false);
	if (Power.IsValid())
	{
		Defaults.AddTag(Power);
	}
	return Defaults;
}
