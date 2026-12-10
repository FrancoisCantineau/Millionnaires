#include "TerminalsPlanetWeatherBridge.h"

#include "PlanetWeatherSubsystem.h"
#include "PlanetWeatherTags.h"
#include "TerminalActor.h"
#include "TerminalSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace TerminalsPlanetWeather
{
	static const FName SignalSource(TEXT("Weather"));
}

bool UTerminalsPlanetWeatherBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTerminalsPlanetWeatherBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(&InWorld);
	if (!Subsystem)
	{
		return;
	}
	Weather = Subsystem;
	Subsystem->OnGlitch.AddDynamic(this, &UTerminalsPlanetWeatherBridge::HandleGlitch);
	InWorld.GetTimerManager().SetTimer(UpdateTimer, FTimerDelegate::CreateUObject(this, &UTerminalsPlanetWeatherBridge::Update),
		FMath::Max(0.1f, UpdateInterval), true);
}

void UTerminalsPlanetWeatherBridge::Deinitialize()
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnGlitch.RemoveDynamic(this, &UTerminalsPlanetWeatherBridge::HandleGlitch);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
	}
	Weather.Reset();
	Super::Deinitialize();
}

void UTerminalsPlanetWeatherBridge::HandleGlitch(float Duration, float Strength)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	GlitchUntil = FMath::Max(GlitchUntil, World->GetTimeSeconds() + FMath::Max(0.f, Duration));
	GlitchStrength = FMath::Max(GlitchStrength, FMath::Clamp(Strength, 0.f, 1.f));
	Update();
}

void UTerminalsPlanetWeatherBridge::Update()
{
	UWorld* World = GetWorld();
	UPlanetWeatherSubsystem* Subsystem = Weather.Get();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UTerminalSubsystem* Terminals = GameInstance ? GameInstance->GetSubsystem<UTerminalSubsystem>() : nullptr;
	if (!Subsystem || !Terminals)
	{
		return;
	}

	float Quality = 1.f - FMath::Clamp(Subsystem->GetEffect(PlanetWeatherTags::Effect_Interference), 0.f, 1.f) * InterferenceScale;
	if (World->GetTimeSeconds() < GlitchUntil)
	{
		Quality = FMath::Min(Quality, 1.f - GlitchStrength * GlitchScale);
	}
	else
	{
		GlitchStrength = 0.f;
	}
	Quality = FMath::Clamp(Quality, 0.f, 1.f);

	// Applied to every terminal each update, so terminals spawned later get it too.
	for (ATerminalActor* Terminal : Terminals->GetTerminals())
	{
		if (Terminal && Terminal->GetWorld() == World)
		{
			Terminal->SetSignalSource(TerminalsPlanetWeather::SignalSource, Quality);
		}
	}
}
