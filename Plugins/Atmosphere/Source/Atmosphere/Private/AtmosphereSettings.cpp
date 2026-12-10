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
