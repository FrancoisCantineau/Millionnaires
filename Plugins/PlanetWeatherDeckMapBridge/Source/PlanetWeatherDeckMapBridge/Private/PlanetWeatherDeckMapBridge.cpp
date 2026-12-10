#include "PlanetWeatherDeckMapBridge.h"

#include "DeckMapSubsystem.h"
#include "PlanetWeatherTags.h"

#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName WeatherSource(TEXT("Weather"));
}

bool UPlanetWeatherDeckMapBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlanetWeatherDeckMapBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(&InWorld))
	{
		Weather = Subsystem;
		Subsystem->OnEventChanged.AddDynamic(this, &UPlanetWeatherDeckMapBridge::HandleEventChanged);
	}
	// Hours left change slowly: every few seconds keeps the label right.
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UPlanetWeatherDeckMapBridge::Refresh), 3.f, true);
	Refresh();
}

void UPlanetWeatherDeckMapBridge::Deinitialize()
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnEventChanged.RemoveDynamic(this, &UPlanetWeatherDeckMapBridge::HandleEventChanged);
	}
	Weather.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Super::Deinitialize();
}

void UPlanetWeatherDeckMapBridge::HandleEventChanged(const FPlanetWeatherActiveEvent& Event, EPlanetWeatherPhase NewPhase)
{
	Refresh();
}

void UPlanetWeatherDeckMapBridge::Refresh()
{
	const UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	UDeckMapSubsystem* Map = UDeckMapSubsystem::Get(this);
	if (!Subsystem || !Map)
	{
		return;
	}
	const UPlanetWeatherDeckMapSettings* Settings = GetDefault<UPlanetWeatherDeckMapSettings>();
	const TArray<FPlanetWeatherForecast> Forecasts = Subsystem->GetForecasts();

	// Pins.
	TArray<FDeckMapMarker> Markers;
	if (Settings->PinAnchor.IsSet())
	{
		int32 Priority = 50;
		for (const FPlanetWeatherForecast& Forecast : Forecasts)
		{
			const bool bRunning = Forecast.Phase != EPlanetWeatherPhase::Forecast;
			FDeckMapMarker Marker;
			Marker.Id = FName(*Forecast.Id.ToString());
			Marker.Kind = bRunning ? TEXT("Danger") : TEXT("Info");
			Marker.Anchor = Settings->PinAnchor;
			Marker.Label = Forecast.StatusText;
			Marker.Detail = Forecast.Description;
			Marker.Glyph = TEXT("~");
			Marker.bPulse = bRunning;
			Marker.Priority = Priority--;
			Markers.Add(Marker);
		}
	}
	Map->SetMarkers(WeatherSource, Markers);

	// Exposed zones.
	TArray<FText> Notes;
	for (const FPlanetWeatherForecast& Forecast : Forecasts)
	{
		if (Forecast.Phase != EPlanetWeatherPhase::Forecast)
		{
			Notes.Add(Forecast.StatusText);
		}
	}
	const float Danger = Settings->ExposedDanger * FMath::Max3(Subsystem->GetEffect(PlanetWeatherTags::Effect_Agitation),
		Subsystem->GetEffect(PlanetWeatherTags::Effect_Debris), Subsystem->GetEffect(PlanetWeatherTags::Effect_Darkness));

	TArray<FGameplayTag> Zones;
	Settings->ExposedZones.GetGameplayTagArray(Zones);
	for (const FGameplayTag& Zone : Zones)
	{
		if (Notes.Num() == 0)
		{
			if (ZonesSet.Contains(Zone))
			{
				Map->ClearZoneState(WeatherSource, Zone);
				ZonesSet.Remove(Zone);
			}
			continue;
		}
		FDeckMapZoneState State;
		State.Notes = Notes;
		State.Danger01 = FMath::Clamp(Danger, 0.f, 1.f);
		Map->SetZoneState(WeatherSource, Zone, State);
		ZonesSet.Add(Zone);
	}
}
