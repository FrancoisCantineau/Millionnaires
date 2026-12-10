#include "PlanetWeatherFlashlightBridge.h"

#include "FlashlightEquipmentComponent.h"
#include "PlanetWeatherSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

bool UPlanetWeatherFlashlightBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlanetWeatherFlashlightBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPlanetWeatherSubsystem* Subsystem = UPlanetWeatherSubsystem::Get(&InWorld))
	{
		Weather = Subsystem;
		Subsystem->OnGlitch.AddDynamic(this, &UPlanetWeatherFlashlightBridge::HandleGlitch);
	}
}

void UPlanetWeatherFlashlightBridge::Deinitialize()
{
	if (UPlanetWeatherSubsystem* Subsystem = Weather.Get())
	{
		Subsystem->OnGlitch.RemoveDynamic(this, &UPlanetWeatherFlashlightBridge::HandleGlitch);
	}
	Weather.Reset();
	Super::Deinitialize();
}

void UPlanetWeatherFlashlightBridge::HandleGlitch(float Duration, float Strength)
{
	UWorld* World = GetWorld();
	APawn* Player = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	UFlashlightEquipmentComponent* Flashlight = Player ? Player->FindComponentByClass<UFlashlightEquipmentComponent>() : nullptr;
	if (!Flashlight || FMath::FRand() > FMath::Clamp(Chance * Strength, 0.f, 1.f))
	{
		return;
	}
	Flashlight->Interfere(Duration, FMath::Clamp(Strength * StrengthScale, 0.f, 1.f));
}
