#include "HydroponicsGrowthBridge.h"

#include "HydroponicsSubsystem.h"
#include "OrganicGrowthSubsystem.h"

namespace HydroponicsGrowthBridgePrivate
{
	const FName Source(TEXT("OrganicGrowth"));
}

void UHydroponicsGrowthBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	UHydroponicsSubsystem* Hydroponics = Collection.InitializeDependency<UHydroponicsSubsystem>();
	Farms = Hydroponics;
	Super::Initialize(Collection);

	Growth = GrowthSubsystem;
	if (GrowthSubsystem)
	{
		// Also fired after a load.
		GrowthSubsystem->OnGrowthChanged.AddDynamic(this, &UHydroponicsGrowthBridge::HandleGrowthChanged);
	}
	if (Hydroponics)
	{
		WeededHandle = Hydroponics->OnWeeded.AddUObject(this, &UHydroponicsGrowthBridge::HandleWeeded);
	}
	HandleGrowthChanged();
}

void UHydroponicsGrowthBridge::Deinitialize()
{
	if (UHydroponicsSubsystem* Hydroponics = Farms.Get())
	{
		Hydroponics->OnWeeded.Remove(WeededHandle);
	}
	if (UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get())
	{
		GrowthSubsystem->OnGrowthChanged.RemoveDynamic(this, &UHydroponicsGrowthBridge::HandleGrowthChanged);
	}
	Growth.Reset();
	Farms.Reset();
	Super::Deinitialize();
}

void UHydroponicsGrowthBridge::HandleGrowthChanged()
{
	const UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	UHydroponicsSubsystem* Hydroponics = Farms.Get();
	if (!GrowthSubsystem || !Hydroponics)
	{
		return;
	}
	for (const FGameplayTag& Zone : Hydroponics->GetFarmZones())
	{
		Hydroponics->SetInfestation(Zone, HydroponicsGrowthBridgePrivate::Source, GrowthSubsystem->GetLevel(Zone));
	}
}

void UHydroponicsGrowthBridge::HandleWeeded(FGameplayTag Zone, int32 BedsCleared, bool bWholeFarm, AActor* Worker)
{
	const UHydroponicsGrowthSettings* Settings = GetDefault<UHydroponicsGrowthSettings>();
	const float Drop = BedsCleared * Settings->DropPerBedCleared + (bWholeFarm ? Settings->DropPerTending : 0.f);
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (GrowthSubsystem && Drop > 0.f && GrowthSubsystem->GetLevel(Zone) > 0.f)
	{
		GrowthSubsystem->Scorch(Zone, Drop, Settings->HoldHours, Worker);
	}
}
