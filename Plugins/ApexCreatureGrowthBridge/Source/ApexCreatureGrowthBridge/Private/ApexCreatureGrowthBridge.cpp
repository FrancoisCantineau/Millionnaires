#include "ApexCreatureGrowthBridge.h"

#include "ApexCreatureSubsystem.h"
#include "OrganicGrowthSubsystem.h"

void UApexCreatureGrowthBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UApexCreatureSubsystem* Subsystem = Collection.InitializeDependency<UApexCreatureSubsystem>();
	Growth = Collection.InitializeDependency<UOrganicGrowthSubsystem>();
	Super::Initialize(Collection);
	Apex = Subsystem;
	if (Subsystem)
	{
		DrainedHandle = Subsystem->OnZoneDrainedNative.AddUObject(this, &UApexCreatureGrowthBridge::HandleZoneDrained);
	}
}

void UApexCreatureGrowthBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnZoneDrainedNative.Remove(DrainedHandle);
	}
	Apex.Reset();
	Growth.Reset();
	Super::Deinitialize();
}

void UApexCreatureGrowthBridge::HandleZoneDrained(const FGameplayTag& Zone)
{
	UOrganicGrowthSubsystem* GrowthSubsystem = Growth.Get();
	if (GrowthSubsystem && ScorchAmount > 0.f && GrowthSubsystem->GetLevel(Zone) > 0.f)
	{
		GrowthSubsystem->Scorch(Zone, ScorchAmount, ScorchHours);
	}
}
