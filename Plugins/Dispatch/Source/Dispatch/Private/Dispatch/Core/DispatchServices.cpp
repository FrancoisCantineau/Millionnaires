#include "Dispatch/Core/DispatchServices.h"

#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"

bool UDispatchZoneService::ResolveTarget_Implementation(UDispatchMissionDefinition* Definition, const TArray<FGameplayTag>& BusyZones, int32 Seed, FDispatchMissionTarget& OutTarget)
{
	OutTarget = FDispatchMissionTarget();
	if (!Definition)
	{
		return false;
	}
	// No world knowledge: the mission goes where it says, resources are not checked.
	OutTarget.Zone = Definition->targetZone;
	OutTarget.Resource = Definition->haulResource;
	OutTarget.ResourceAvailable = 0.f;
	OutTarget.TravelCost = 0.f;
	OutTarget.Danger01 = Definition->baseDanger01;
	if (OutTarget.Zone.IsValid())
	{
		if (BusyZones.Contains(OutTarget.Zone))
		{
			return false;
		}
		FString Name = OutTarget.Zone.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot))
		{
			Name.RightChopInline(Dot + 1);
		}
		OutTarget.ZoneName = FText::FromString(Name);
	}
	return true;
}

float UDispatchZoneService::CollectResource_Implementation(const FDispatchMissionTarget& Target, FGameplayTag Resource, float Wanted)
{
	return Wanted;
}

bool UDispatchZoneService::CollectBonusFind_Implementation(const FDispatchMissionTarget& Target, int32 Seed, float Amount, FDispatchHaulEntry& OutHaul)
{
	return false;
}

float UDispatchZoneService::GetZoneDanger_Implementation(const FDispatchMissionTarget& Target)
{
	return Target.Danger01;
}

void UDispatchZoneService::ReportZoneDanger_Implementation(FGameplayTag Zone, FName Source, float Delta)
{
}

void UDispatchZoneService::DiscoverZone_Implementation(FGameplayTag Zone)
{
}

void UDispatchZoneService::OnAgentLost_Implementation(FName AgentId, FGameplayTag Zone, EDispatchAgentStatus Status)
{
}

bool UDispatchZoneService::GetZoneWorldLocation_Implementation(FGameplayTag Zone, FVector& OutLocation)
{
	return false;
}

FGameplayTag UDispatchZoneService::FindZoneAtLocation_Implementation(FVector Location)
{
	return FGameplayTag();
}

void UDispatchZoneService::OnDaysPassed_Implementation(float Days)
{
}

bool UDispatchZoneService::IsZoneKnown_Implementation(FGameplayTag Zone)
{
	return false;
}

bool UDispatchLoadoutService::GetGearStats_Implementation(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats)
{
	if (const UDispatchGearDefinition* Gear = Cast<UDispatchGearDefinition>(Item.LoadSynchronous()))
	{
		OutStats = Gear->Stats;
		if (OutStats.DisplayName.IsEmpty())
		{
			OutStats.DisplayName = FText::FromName(Gear->GetFName());
		}
		return true;
	}
	return false;
}

void UDispatchCrewService::DescribeAgent_Implementation(FName AgentId, const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& Team, FText& OutTitle, TArray<FDispatchAgentTrait>& OutTraits)
{
	const UDispatchAgentProfile* Profile = Dispatch ? Dispatch->GetAgentProfile(AgentId) : nullptr;
	OutTitle = Profile ? Profile->Role : FText::GetEmpty();
	OutTraits.Reset();
}

void UDispatchLoadoutService::OnGearBroken_Implementation(FName AgentId, const FDispatchLoadoutEntry& Entry)
{
}
