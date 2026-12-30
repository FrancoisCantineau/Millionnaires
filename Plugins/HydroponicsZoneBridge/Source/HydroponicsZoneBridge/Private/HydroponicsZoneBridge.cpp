#include "HydroponicsZoneBridge.h"

#include "HydroponicsSettings.h"
#include "HydroponicsSubsystem.h"
#include "ZoneResourceSubsystem.h"

namespace HydroponicsZoneBridgePrivate
{
	const FName Source(TEXT("Hydroponics"));
}

void UHydroponicsZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UHydroponicsSubsystem* Hydroponics = Collection.InitializeDependency<UHydroponicsSubsystem>();
	UZoneResourceSubsystem* ZoneStocks = Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);

	Farms = Hydroponics;
	Zones = ZoneStocks;
	if (Hydroponics && ZoneStocks)
	{
		RipeHandle = Hydroponics->OnRipeUnitsChanged.AddUObject(this, &UHydroponicsZoneBridge::HandleRipeUnits);
		ZoneStocks->OnStockChanged.AddDynamic(this, &UHydroponicsZoneBridge::HandleStockChanged);
		SetNaturalRegen(false);
	}
}

void UHydroponicsZoneBridge::Deinitialize()
{
	if (UHydroponicsSubsystem* Hydroponics = Farms.Get())
	{
		Hydroponics->OnRipeUnitsChanged.Remove(RipeHandle);
	}
	if (UZoneResourceSubsystem* ZoneStocks = Zones.Get())
	{
		ZoneStocks->OnStockChanged.RemoveDynamic(this, &UHydroponicsZoneBridge::HandleStockChanged);
		SetNaturalRegen(true);
	}
	Farms.Reset();
	Zones.Reset();
	Super::Deinitialize();
}

void UHydroponicsZoneBridge::SetNaturalRegen(bool bOn) const
{
	const UHydroponicsSubsystem* Hydroponics = Farms.Get();
	UZoneResourceSubsystem* ZoneStocks = Zones.Get();
	if (!Hydroponics || !ZoneStocks)
	{
		return;
	}
	for (const FGameplayTag& Zone : Hydroponics->GetFarmZones())
	{
		for (const FHydroCrop& Crop : UHydroponicsSettings::Get()->Crops)
		{
			ZoneStocks->SetRegenMultiplier(Zone, Crop.Produce, HydroponicsZoneBridgePrivate::Source, bOn ? 1.f : 0.f);
		}
	}
}

void UHydroponicsZoneBridge::HandleRipeUnits(FGameplayTag Zone, FGameplayTag Produce, float Delta, bool bTakenOutside)
{
	UZoneResourceSubsystem* ZoneStocks = Zones.Get();
	if (!ZoneStocks || bTakenOutside)
	{
		return; // the stock went down first
	}
	TGuardValue<bool> Guard(bMovingStock, true);
	if (Delta > 0.f)
	{
		// Not capped: what is on the beds is really there.
		ZoneStocks->AddResource(Zone, Produce, Delta, /*bClampToMax*/ false);
	}
	else
	{
		ZoneStocks->TakeResource(Zone, Produce, -Delta, /*bIncludeChildZones*/ false);
	}
}

void UHydroponicsZoneBridge::HandleStockChanged(FGameplayTag Zone, FGameplayTag Resource, float NewAmount, float Delta)
{
	UHydroponicsSubsystem* Hydroponics = Farms.Get();
	if (Hydroponics && !bMovingStock && Delta < 0.f && Hydroponics->GetFarmZones().Contains(Zone))
	{
		Hydroponics->ReduceRipe(Zone, Resource, NewAmount);
	}
}
