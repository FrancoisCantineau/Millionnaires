#include "ProvisionsZoneBridge.h"

#include "ProvisionsSubsystem.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"

void UProvisionsZoneBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UProvisionsSubsystem* Food = Collection.InitializeDependency<UProvisionsSubsystem>();
	Zones = Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);

	Provisions = Food;
	if (Food)
	{
		SpoilHandle = Food->OnSpoilStep.AddUObject(this, &UProvisionsZoneBridge::HandleSpoilStep);
	}
}

void UProvisionsZoneBridge::Deinitialize()
{
	if (UProvisionsSubsystem* Food = Provisions.Get())
	{
		Food->OnSpoilStep.Remove(SpoilHandle);
	}
	Provisions.Reset();
	Zones.Reset();
	Super::Deinitialize();
}

void UProvisionsZoneBridge::HandleSpoilStep(float Days)
{
	const UProvisionsSubsystem* Food = Provisions.Get();
	UZoneResourceSubsystem* ZoneStocks = Zones.Get();
	if (!Food || !ZoneStocks)
	{
		return;
	}
	for (const UZoneDefinition* Definition : ZoneStocks->GetAllZones())
	{
		const FGameplayTag Zone = Definition ? Definition->ZoneTag : FGameplayTag();
		if (!Zone.IsValid() || Food->IsIgnored(Zone))
		{
			continue;
		}
		const bool bCold = Food->IsCold(Zone);
		for (const FZoneResourceStockState& Line : ZoneStocks->GetStocksInZone(Zone, /*bIncludeChildZones*/ false))
		{
			FGameplayTag Becomes;
			float Units = 0.f;
			const float Lost = Food->GetSpoiled(Line.Resource, Line.Amount, bCold, Days, Becomes, Units);
			if (Lost > 0.f)
			{
				ZoneStocks->TakeResource(Zone, Line.Resource, Lost, /*bIncludeChildZones*/ false);
				if (Units > 0.f)
				{
					ZoneStocks->AddResource(Zone, Becomes, Units);
				}
			}
		}
	}
}
