// UDispatchSubsystem: Gear (loadouts, wear, team stats).
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchSubsystemPrivate.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Dispatch/Agents/DispatchAgentComponent.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Map/DispatchMissionSiteActor.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Dispatch/Missions/DispatchMissionEvent.h"
#include "DispatchModule.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "StructUtils/InstancedStruct.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Gear

bool UDispatchSubsystem::GetGearStats(const TSoftObjectPtr<UObject>& Item, FDispatchGearStats& OutStats) const
{
	OutStats = FDispatchGearStats();
	return LoadoutService && !Item.IsNull() && LoadoutService->GetGearStats(Item, OutStats);
}

FDispatchGearStats UDispatchSubsystem::GetAgentGearTotals(FName AgentId) const
{
	FDispatchGearStats Total;
	Total.WearPerMission01 = 0.f;
	Total.WearPerEncounter01 = 0.f;

	const FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent)
	{
		return Total;
	}

	float CombatMiss = 1.f;
	for (const FDispatchLoadoutEntry& Entry : Agent->Loadout)
	{
		FDispatchGearStats Stats;
		if (!Entry.IsUsable() || !GetGearStats(Entry.Item, Stats))
		{
			continue;
		}
		// Worn gear still works, but less: half its value at condition 0+.
		const float Quality = 0.5f + 0.5f * FMath::Clamp(Entry.Condition01, 0.f, 1.f);
		for (const TPair<EDispatchMissionSkill, int32>& Bonus : Stats.SkillBonus10)
		{
			Total.SkillBonus10.FindOrAdd(Bonus.Key) += FMath::RoundToInt(Bonus.Value * Quality);
		}
		Total.SuccessBonus01 += Stats.SuccessBonus01 * Quality;
		Total.Protection01 = FMath::Min(0.9f, Total.Protection01 + Stats.Protection01 * Quality);
		CombatMiss *= 1.f - FMath::Clamp(Stats.CombatPower01 * Quality, 0.f, 1.f);
		Total.CarryBonus += Stats.CarryBonus;
	}
	Total.CombatPower01 = 1.f - CombatMiss;
	return Total;
}

void UDispatchSubsystem::WearAgentGear(FName AgentId, float Wear01, bool bWeaponsOnly, FRandomStream& Rng)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent)
	{
		return;
	}

	TArray<FDispatchLoadoutEntry> Broken;
	TArray<FText> BrokenNames;
	for (int32 i = Agent->Loadout.Num() - 1; i >= 0; --i)
	{
		FDispatchLoadoutEntry& Entry = Agent->Loadout[i];
		FDispatchGearStats Stats;
		if (!Entry.IsUsable() || !GetGearStats(Entry.Item, Stats))
		{
			continue;
		}
		if (bWeaponsOnly && Stats.CombatPower01 <= 0.f)
		{
			continue;
		}
		const bool bEncounter = Wear01 < 0.f;
		Entry.Condition01 = FMath::Max(0.f, Entry.Condition01 - (bEncounter ? Stats.WearPerEncounter01 : Wear01));
		if (bEncounter && Stats.BreakChancePerEncounter01 > 0.f && Rng.FRand() < Stats.BreakChancePerEncounter01)
		{
			Entry.Condition01 = 0.f;
		}
		if (Entry.Condition01 <= 0.f)
		{
			Broken.Add(Entry);
			BrokenNames.Add(Stats.DisplayName);
			Agent->Loadout.RemoveAt(i);
		}
	}

	const FGuid MissionId = Agent->CurrentMissionId;
	for (int32 i = 0; i < Broken.Num(); ++i)
	{
		if (LoadoutService)
		{
			LoadoutService->OnGearBroken(AgentId, Broken[i]);
		}
		SayLine(MissionId, AgentId, GetRadioLines()->GearBroken, Rng, DispatchTags::Log_Alert, 0.f, NAME_None, BrokenNames[i]);
	}
	NotifyAgentChanged(AgentId);
}

bool UDispatchSubsystem::EquipAgentFromStockpile(FName AgentId, int32 StockpileItemIndex)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsInShip() || !StockpileItems.IsValidIndex(StockpileItemIndex))
	{
		return false;
	}
	const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous();
	const int32 Slots = Profile ? Profile->MaxLoadoutSlots : 2;
	if (Agent->Loadout.Num() >= Slots)
	{
		return false;
	}

	const FDispatchStockpileItem Line = StockpileItems[StockpileItemIndex];
	FDispatchGearStats Stats;
	if (!GetGearStats(Line.Item, Stats))
	{
		return false;
	}
	if (TakeItemFromStockpile(StockpileItemIndex, 1) != 1)
	{
		return false;
	}

	Agent = FindAgent(AgentId);
	if (!Agent)
	{
		return false;
	}
	FDispatchLoadoutEntry& Entry = Agent->Loadout.AddDefaulted_GetRef();
	Entry.Item = Line.Item;
	Entry.Condition01 = Line.Condition01;
	NotifyAgentChanged(AgentId);
	return true;
}

bool UDispatchSubsystem::UnequipAgent(FName AgentId, int32 LoadoutIndex)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsInShip() || !Agent->Loadout.IsValidIndex(LoadoutIndex))
	{
		return false;
	}
	const FDispatchLoadoutEntry Entry = Agent->Loadout[LoadoutIndex];
	Agent->Loadout.RemoveAt(LoadoutIndex);
	NotifyAgentChanged(AgentId);
	AddItemToStockpile(Entry.Item, 1, Entry.Condition01);
	return true;
}

float UDispatchSubsystem::GetTeamCombatPower(const TArray<FName>& AgentIds) const
{
	float Miss = 1.f;
	for (const FName& Id : AgentIds)
	{
		Miss *= 1.f - FMath::Clamp(GetAgentGearTotals(Id).CombatPower01, 0.f, 1.f);
	}
	return 1.f - Miss;
}

float UDispatchSubsystem::GetBestTeamSkill(const TArray<FName>& AgentIds, EDispatchMissionSkill Skill) const
{
	float Best = 0.f;
	for (const FName& Id : AgentIds)
	{
		Best = FMath::Max(Best, GetEffectiveSkill10(Id, Skill));
	}
	return Best;
}

FGameplayTagContainer UDispatchSubsystem::GetTeamTraits(const TArray<FName>& AgentIds) const
{
	FGameplayTagContainer Traits;
	for (const FName& Id : AgentIds)
	{
		if (const UDispatchAgentProfile* Profile = GetAgentProfile(Id))
		{
			Traits.AppendTags(Profile->Traits);
		}
		if (const FDispatchAgentState* Agent = FindAgent(Id))
		{
			Traits.AppendTags(Agent->Conditions);
		}
	}
	return Traits;
}

float UDispatchSubsystem::GetTeamCarryCapacity(const TArray<FName>& AgentIds) const
{
	float Total = 0.f;
	for (const FName& Id : AgentIds)
	{
		const UDispatchAgentProfile* Profile = GetAgentProfile(Id);
		const float Carried = (Profile ? Profile->CarryCapacity : 4.f) + GetAgentGearTotals(Id).CarryBonus;
		Total += Carried * (CrewService ? FMath::Max(0.f, CrewService->GetCarryMultiplier(Id)) : 1.f);
	}
	return Total;
}

#undef LOCTEXT_NAMESPACE
