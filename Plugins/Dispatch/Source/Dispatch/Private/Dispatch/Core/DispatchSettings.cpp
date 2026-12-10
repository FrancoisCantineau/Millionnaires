#include "Dispatch/Core/DispatchSettings.h"

UDispatchSettings::UDispatchSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Dispatch");
	CrewStressOnEvents.Add(TEXT("Event.Crew.Taken"), 0.12f);
	CrewStressOnEvents.Add(TEXT("Event.Crew.Arrived"), -0.1f);
}
