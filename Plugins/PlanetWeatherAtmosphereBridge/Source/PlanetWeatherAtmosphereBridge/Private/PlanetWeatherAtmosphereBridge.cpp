#include "PlanetWeatherAtmosphereBridge.h"

#include "PlanetWeatherTags.h"
#include "TensionSubsystem.h"

#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName WeatherTensionKey(TEXT("PlanetWeather"));
}

bool UPlanetWeatherAtmosphereBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlanetWeatherAtmosphereBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(&InWorld))
	{
		Weather = Subsystem;
		Subsystem->OnEventChanged.AddDynamic(this, &UPlanetWeatherAtmosphereBridge::HandleEventChanged);
		Subsystem->OnStrike.AddDynamic(this, &UPlanetWeatherAtmosphereBridge::HandleStrike);
	}
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UPlanetWeatherAtmosphereBridge::Refresh), 0.5f, true);
}

void UPlanetWeatherAtmosphereBridge::Deinitialize()
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnEventChanged.RemoveDynamic(this, &UPlanetWeatherAtmosphereBridge::HandleEventChanged);
		Subsystem->OnStrike.RemoveDynamic(this, &UPlanetWeatherAtmosphereBridge::HandleStrike);
	}
	Weather.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UPlanetWeatherAtmosphereBridge::Refresh()
{
	const UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	if (!Subsystem || !Tension)
	{
		return;
	}
	const float Value = Subsystem->GetEffect(PlanetWeatherTags::Effect_Dread) * DreadTension
		+ Subsystem->GetEffect(PlanetWeatherTags::Effect_Darkness) * DarknessTension;
	if (Value > 0.001f)
	{
		Tension->SetSustained(WeatherTensionKey, Value);
	}
	else
	{
		Tension->ClearSustained(WeatherTensionKey);
	}
}

void UPlanetWeatherAtmosphereBridge::HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase)
{
	if (NewPhase == EPlanetWeatherPhase::RampIn)
	{
		if (UTensionSubsystem* Tension = UTensionSubsystem::Get(this))
		{
			Tension->AddImpulse(StartImpulse);
		}
	}
}

void UPlanetWeatherAtmosphereBridge::HandleStrike(const FPlanetWeatherStrike& Strike)
{
	if (Strike.Strength < StrikeThreshold)
	{
		return;
	}
	if (UTensionSubsystem* Tension = UTensionSubsystem::Get(this))
	{
		Tension->AddImpulse(StrikeImpulse * Strike.Strength);
	}
}
