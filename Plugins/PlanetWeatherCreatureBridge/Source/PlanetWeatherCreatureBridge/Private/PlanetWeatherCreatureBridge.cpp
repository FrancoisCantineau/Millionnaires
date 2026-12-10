#include "PlanetWeatherCreatureBridge.h"

#include "Director/CreatureDirectorSubsystem.h"
#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherTags.h"

#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName WeatherBoostKey(TEXT("PlanetWeather"));
}

bool UPlanetWeatherCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlanetWeatherCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// The weather moves over game minutes: once a second is plenty.
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UPlanetWeatherCreatureBridge::Refresh), 1.f, true);
}

void UPlanetWeatherCreatureBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		if (UCreatureDirectorSubsystem* Director = World->GetSubsystem<UCreatureDirectorSubsystem>())
		{
			Director->SetAggressionBoost(WeatherBoostKey, 0.f);
		}
	}
	Super::Deinitialize();
}

void UPlanetWeatherCreatureBridge::Refresh()
{
	UWorld* World = GetWorld();
	const UPlanetWeatherSubsystem* Weather = UPlanetWeatherSubsystem::Get(World);
	UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!Weather || !Director)
	{
		return;
	}
	const float Boost = Weather->GetEffect(PlanetWeatherTags::Effect_Agitation) * AgitationBoost
		+ Weather->GetEffect(PlanetWeatherTags::Effect_Darkness) * DarknessBoost;
	Director->SetAggressionBoost(WeatherBoostKey, FMath::Clamp(Boost, 0.f, MaxBoost));
}
