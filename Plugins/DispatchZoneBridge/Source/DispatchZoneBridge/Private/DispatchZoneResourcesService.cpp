#include "DispatchZoneResourcesService.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "DispatchZoneBridgeLog.h"
#include "Engine/GameInstance.h"
#include "Text/GameTextSettings.h"
#include "ZoneDefinition.h"
#include "ZoneResourceSubsystem.h"
#include "ZoneVolume.h"

namespace DispatchZoneBridge
{
	static const FName LossesSource(TEXT("Dispatch.Losses"));

	static EZoneResourceSort ToSort(EDispatchZonePreference Preference)
	{
		switch (Preference)
		{
		case EDispatchZonePreference::Nearest: return EZoneResourceSort::Nearest;
		case EDispatchZonePreference::Safest: return EZoneResourceSort::Safest;
		case EDispatchZonePreference::Richest: return EZoneResourceSort::Richest;
		default: return EZoneResourceSort::Balanced;
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Service

UZoneResourceSubsystem* UDispatchZoneResourcesService::GetZones() const
{
	const UGameInstance* GI = Dispatch ? Dispatch->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UZoneResourceSubsystem>() : nullptr;
}

void UDispatchZoneResourcesService::FillTargetFromZone(FGameplayTag Zone, FDispatchMissionTarget& OutTarget) const
{
	OutTarget.Zone = Zone;
	const UZoneResourceSubsystem* Zones = GetZones();
	const UZoneDefinition* Def = Zones ? Zones->GetZoneDefinition(Zone) : nullptr;
	if (Def)
	{
		OutTarget.ZoneName = Def->GetDisplayNameOrTag();
		OutTarget.ZoneTraits = Def->ZoneTraits;
		OutTarget.TravelCost = Def->TravelCost;
	}
	else
	{
		FString Name = Zone.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot))
		{
			Name.RightChopInline(Dot + 1);
		}
		// A repair can be needed where there is nothing to bring back, so without a Zone Definition.
		OutTarget.ZoneName = GameText::Get(FName(*(TEXT("DispatchZone.Name.") + Zone.ToString())), FText::FromString(Name));
	}
	if (Zones)
	{
		OutTarget.Danger01 = Zones->GetDanger(Zone);
	}
}

bool UDispatchZoneResourcesService::ResolveTarget_Implementation(UDispatchMissionDefinition* Definition, const TArray<FGameplayTag>& BusyZones, int32 Seed, FDispatchMissionTarget& OutTarget)
{
	OutTarget = FDispatchMissionTarget();
	UZoneResourceSubsystem* Zones = GetZones();
	if (!Definition || !Zones)
	{
		return Super::ResolveTarget_Implementation(Definition, BusyZones, Seed, OutTarget);
	}

	if (!Definition->haulResource.IsValid())
	{
		// Repair, rescue, exploration: the mission says where.
		if (!Definition->targetZone.IsValid())
		{
			return Super::ResolveTarget_Implementation(Definition, BusyZones, Seed, OutTarget);
		}
		if (BusyZones.Contains(Definition->targetZone))
		{
			return false;
		}
		FillTargetFromZone(Definition->targetZone, OutTarget);
		if (OutTarget.Danger01 <= 0.f)
		{
			OutTarget.Danger01 = Definition->baseDanger01;
		}
		return true;
	}

	FZoneResourceQuery Query;
	Query.Resource = Definition->haulResource;
	Query.MinAmount = FMath::Max(0.01f, Definition->minResourceInZone);
	Query.WithinZone = Definition->targetZone;
	Query.ExcludedZones = FGameplayTagContainer::CreateFromArray(BusyZones);
	Query.RequiredTraits = Definition->requiredZoneTraits;
	Query.Sort = DispatchZoneBridge::ToSort(Definition->zonePreference);
	Query.bOnlyKnownZones = true;

	const TArray<FZoneResourceQueryResult> Results = Zones->FindZonesWithResource(Query);
	if (Results.Num() == 0)
	{
		UE_LOG(LogDispatchZoneBridge, Verbose, TEXT("No known zone with %s for %s."), *Query.Resource.ToString(), *GetNameSafe(Definition));
		return false;
	}

	// Mostly the best, sometimes the next one: weights 1, 1/2, 1/3...
	const int32 Count = FMath::Clamp(PickAmongBest, 1, Results.Num());
	float Sum = 0.f;
	for (int32 i = 0; i < Count; ++i)
	{
		Sum += 1.f / static_cast<float>(i + 1);
	}
	FRandomStream Rng(Seed);
	float Pick = Rng.FRand() * Sum;
	int32 Chosen = 0;
	for (; Chosen < Count - 1; ++Chosen)
	{
		Pick -= 1.f / static_cast<float>(Chosen + 1);
		if (Pick <= 0.f)
		{
			break;
		}
	}

	const FZoneResourceQueryResult& Result = Results[Chosen];
	FillTargetFromZone(Result.Zone, OutTarget);
	OutTarget.Resource = Definition->haulResource;
	OutTarget.ResourceAvailable = Result.Available;
	OutTarget.TravelCost = Result.TravelCost;
	OutTarget.Danger01 = Result.Danger01;
	return true;
}

float UDispatchZoneResourcesService::CollectResource_Implementation(const FDispatchMissionTarget& Target, FGameplayTag Resource, float Wanted)
{
	UZoneResourceSubsystem* Zones = GetZones();
	if (!Zones || !Target.Zone.IsValid())
	{
		return Super::CollectResource_Implementation(Target, Resource, Wanted);
	}
	return Zones->TakeResource(Target.Zone, Resource, Wanted);
}

bool UDispatchZoneResourcesService::CollectBonusFind_Implementation(const FDispatchMissionTarget& Target, int32 Seed, float Amount, FDispatchHaulEntry& OutHaul)
{
	OutHaul = FDispatchHaulEntry();
	UZoneResourceSubsystem* Zones = GetZones();
	if (!Zones || !Target.Zone.IsValid() || Amount <= 0.f)
	{
		return false;
	}

	// Something else the zone still holds (a medkit in the kitchen, ammo in the suites...).
	TArray<FZoneResourceStockState> Lines;
	for (const FZoneResourceStockState& Line : Zones->GetStocksInZone(Target.Zone))
	{
		if (Line.Amount > 0.f && !(Target.Resource.IsValid() && Line.Resource.MatchesTag(Target.Resource)))
		{
			Lines.Add(Line);
		}
	}
	if (Lines.Num() == 0)
	{
		return false;
	}
	FRandomStream Rng(Seed);
	const FZoneResourceStockState& Line = Lines[Rng.RandRange(0, Lines.Num() - 1)];
	const float Taken = Zones->TakeResource(Line.Zone, Line.Resource, FMath::Min(Amount, Line.Amount), /*bIncludeChildZones*/ false);
	if (Taken <= 0.f)
	{
		return false;
	}
	OutHaul.Resource = Line.Resource;
	OutHaul.Amount = Taken;
	return true;
}

float UDispatchZoneResourcesService::GetZoneDanger_Implementation(const FDispatchMissionTarget& Target)
{
	const UZoneResourceSubsystem* Zones = GetZones();
	return (Zones && Target.Zone.IsValid()) ? Zones->GetDanger(Target.Zone) : Target.Danger01;
}

void UDispatchZoneResourcesService::ReportZoneDanger_Implementation(FGameplayTag Zone, FName Source, float Delta)
{
	if (UZoneResourceSubsystem* Zones = GetZones())
	{
		Zones->AddDangerModifier(Zone, Source.IsNone() ? FName(TEXT("Dispatch.Reports")) : Source, Delta);
	}
}

void UDispatchZoneResourcesService::DiscoverZone_Implementation(FGameplayTag Zone)
{
	if (UZoneResourceSubsystem* Zones = GetZones())
	{
		Zones->MarkZoneKnown(Zone);
	}
}

bool UDispatchZoneResourcesService::IsZoneKnown_Implementation(FGameplayTag Zone)
{
	const UZoneResourceSubsystem* Zones = GetZones();
	return Zones && Zones->IsZoneKnown(Zone);
}

void UDispatchZoneResourcesService::OnAgentLost_Implementation(FName AgentId, FGameplayTag Zone, EDispatchAgentStatus Status)
{
	UZoneResourceSubsystem* Zones = GetZones();
	if (Zones && Zone.IsValid() && DangerPerLostAgent01 > 0.f)
	{
		Zones->AddDangerModifier(Zone, DispatchZoneBridge::LossesSource, DangerPerLostAgent01, 0.f, 1.f);
	}
}

bool UDispatchZoneResourcesService::GetZoneWorldLocation_Implementation(FGameplayTag Zone, FVector& OutLocation)
{
	const UZoneResourceSubsystem* Zones = GetZones();
	if (!Zones || !Zone.IsValid())
	{
		return false;
	}
	for (const AZoneVolume* Volume : Zones->GetVolumesOfZone(Zone))
	{
		if (Volume)
		{
			OutLocation = Volume->GetActorLocation();
			return true;
		}
	}
	return false;
}

FGameplayTag UDispatchZoneResourcesService::FindZoneAtLocation_Implementation(FVector Location)
{
	const UZoneResourceSubsystem* Zones = GetZones();
	return Zones ? Zones->FindZoneAtLocation(Location) : FGameplayTag();
}

void UDispatchZoneResourcesService::OnDaysPassed_Implementation(float Days)
{
	if (!bAdvanceZoneStocksWithDispatchDays)
	{
		return;
	}
	if (UZoneResourceSubsystem* Zones = GetZones())
	{
		Zones->AdvanceDays(Days);
	}
}

// ---------------------------------------------------------------------------------------------
// Installer

void UDispatchZoneBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Collection.InitializeDependency<UZoneResourceSubsystem>();
	Super::Initialize(Collection);

	if (!Dispatch)
	{
		return;
	}
	Service = NewObject<UDispatchZoneResourcesService>(this);
	Dispatch->SetZoneService(Service);
	UE_LOG(LogDispatchZoneBridge, Log, TEXT("Dispatch now reads the ship's zones (ZoneResources)."));
}

void UDispatchZoneBridgeSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		UDispatchSubsystem* Dispatch = GI->GetSubsystem<UDispatchSubsystem>();
		if (Dispatch && Dispatch->GetZoneService() == Service)
		{
			Dispatch->SetZoneService(nullptr);
		}
	}
	Service = nullptr;
	Super::Deinitialize();
}
