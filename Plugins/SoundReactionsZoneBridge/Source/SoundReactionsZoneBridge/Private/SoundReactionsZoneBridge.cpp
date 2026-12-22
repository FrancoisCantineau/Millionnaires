#include "SoundReactionsZoneBridge.h"

#include "SoundReactionsSubsystem.h"
#include "ZoneResourceSubsystem.h"

#include "Engine/World.h"

bool USoundReactionsZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USoundReactionsZoneBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	USoundReactionsSubsystem* Sounds = USoundReactionsSubsystem::Get(&InWorld);
	if (!Sounds)
	{
		return; // dedicated server
	}
	TWeakObjectPtr<UZoneResourceSubsystem> WeakZones = UZoneResourceSubsystem::Get(&InWorld);
	Sounds->SetAreaResolver([WeakZones](const FVector& Location)
	{
		const UZoneResourceSubsystem* Zones = WeakZones.Get();
		return Zones ? Zones->FindZoneAtLocation(Location) : FGameplayTag();
	});
}
