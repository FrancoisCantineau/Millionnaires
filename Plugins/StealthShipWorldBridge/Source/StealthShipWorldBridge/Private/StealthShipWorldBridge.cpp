#include "StealthShipWorldBridge.h"

#include "Engine/World.h"
#include "Map/Events/IncidentManager.h"
#include "StealthSubsystem.h"
#include "ZoneResourceSubsystem.h"

bool UStealthShipWorldBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStealthShipWorldBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(&InWorld))
	{
		MaskingHandle = Stealth->OnGatherMasking.AddUObject(this, &UStealthShipWorldBridge::AddHum);
	}
}

void UStealthShipWorldBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UStealthSubsystem* Stealth = World ? World->GetSubsystem<UStealthSubsystem>() : nullptr)
	{
		Stealth->OnGatherMasking.Remove(MaskingHandle);
	}
	Super::Deinitialize();
}

void UStealthShipWorldBridge::AddHum(const FVector& Location, float& Masking) const
{
	const UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(this);
	const FGameplayTag Zone = Zones ? Zones->FindZoneAtLocation(Location) : FGameplayTag();
	if (!Zone.IsValid())
	{
		return;
	}
	const UIncidentManager* Incidents = UIncidentManager::Get(this);
	if (Incidents && Incidents->IsPowerCut(Zone))
	{
		return;
	}
	const UStealthShipSettings* Settings = GetDefault<UStealthShipSettings>();
	float Hum = Settings->DefaultMasking;
	FGameplayTag Best;
	for (const FZoneHum& Line : Settings->Zones)
	{
		if (Line.Zone.IsValid() && Zone.MatchesTag(Line.Zone) && (!Best.IsValid() || Line.Zone.MatchesTag(Best)))
		{
			Best = Line.Zone;
			Hum = Line.Masking;
		}
	}
	Masking = FMath::Max(Masking, Hum);
}
