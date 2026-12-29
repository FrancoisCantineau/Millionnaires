// UDispatchSubsystem: Stockpile and upkeep.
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
// Stockpile

float UDispatchSubsystem::GetStockpileAmount(FGameplayTag Resource) const
{
	float Total = 0.f;
	for (const TPair<FGameplayTag, float>& Pair : StockpileResources)
	{
		if (Pair.Key.MatchesTag(Resource))
		{
			Total += Pair.Value;
		}
	}
	return Total;
}

void UDispatchSubsystem::AddToStockpile(FGameplayTag Resource, float Amount)
{
	if (!Resource.IsValid() || Amount <= 0.f)
	{
		return;
	}
	const float NewAmount = (StockpileResources.FindOrAdd(Resource) += Amount);

	// Supplies back above the alert level can alert again later.
	for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
	{
		if (Resource.MatchesTag(Rule.Resource))
		{
			const float Days = GetDaysOfSupply(Rule.Resource);
			if (Days < 0.f || Days >= Rule.LowSupplyDays)
			{
				LowSupplyAlerted.Remove(Rule.Resource);
			}
		}
	}
	OnStockpileChanged.Broadcast(Resource, NewAmount);
}

float UDispatchSubsystem::TakeFromStockpile(FGameplayTag Resource, float Amount)
{
	if (!Resource.IsValid() || Amount <= 0.f)
	{
		return 0.f;
	}

	// Child tags count (Resource.Food takes Resource.Food.Fresh too). Stable order: by name.
	TArray<FGameplayTag> Keys;
	for (const TPair<FGameplayTag, float>& Pair : StockpileResources)
	{
		if (Pair.Key.MatchesTag(Resource) && Pair.Value > 0.f)
		{
			Keys.Add(Pair.Key);
		}
	}
	Keys.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.GetTagName().LexicalLess(B.GetTagName()); });

	float Remaining = Amount;
	for (const FGameplayTag& Key : Keys)
	{
		float& Stock = StockpileResources.FindChecked(Key);
		const float Taken = FMath::Min(Stock, Remaining);
		Stock -= Taken;
		if (Stock <= DispatchPrivate::Epsilon)
		{
			Stock = 0.f;
		}
		Remaining -= Taken;
		const float NewAmount = Stock;
		OnStockpileChanged.Broadcast(Key, NewAmount);
		if (Remaining <= DispatchPrivate::Epsilon)
		{
			break;
		}
	}
	return Amount - FMath::Max(0.f, Remaining);
}

TArray<FDispatchUpkeepRule> UDispatchSubsystem::GetUpkeepRules() const
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	if (Settings->UpkeepRules.Num() > 0)
	{
		return Settings->UpkeepRules;
	}
	FDispatchUpkeepRule Food;
	Food.Resource = DispatchTags::Resource_Food;
	return { Food };
}

void UDispatchSubsystem::SetUpkeepMultiplier(FName Source, FGameplayTag Resource, float Multiplier)
{
	if (Source.IsNone() || !Resource.IsValid())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Multiplier, 1.f))
	{
		if (TMap<FGameplayTag, float>* Resources = UpkeepMultipliers.Find(Source))
		{
			Resources->Remove(Resource);
			if (Resources->Num() == 0)
			{
				UpkeepMultipliers.Remove(Source);
			}
		}
		return;
	}
	UpkeepMultipliers.FindOrAdd(Source).Add(Resource, FMath::Max(0.f, Multiplier));
}

float UDispatchSubsystem::GetUpkeepMultiplier(FGameplayTag Resource) const
{
	float Total = 1.f;
	for (const TPair<FName, TMap<FGameplayTag, float>>& Source : UpkeepMultipliers)
	{
		for (const TPair<FGameplayTag, float>& Pair : Source.Value)
		{
			if (Resource.MatchesTag(Pair.Key))
			{
				Total *= Pair.Value;
			}
		}
	}
	return Total;
}

float UDispatchSubsystem::GetDaysOfSupply(FGameplayTag Resource) const
{
	float PerDay = 0.f;
	const int32 Mouths = CountCrewInShipOrOut();
	for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
	{
		if (Rule.Resource.IsValid() && (Rule.Resource.MatchesTag(Resource) || Resource.MatchesTag(Rule.Resource)))
		{
			PerDay += Rule.PerAgentPerDay * Mouths * GetUpkeepMultiplier(Rule.Resource);
		}
	}
	if (PerDay <= DispatchPrivate::Epsilon)
	{
		return -1.f;
	}
	return GetStockpileAmount(Resource) / PerDay;
}

void UDispatchSubsystem::ApplyUpkeep()
{
	const int32 Mouths = CountCrewInShipOrOut();
	if (Mouths <= 0)
	{
		return;
	}

	for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
	{
		if (!Rule.Resource.IsValid() || Rule.PerAgentPerDay <= 0.f)
		{
			continue;
		}
		const float FullNeed = Rule.PerAgentPerDay * Mouths;
		const float Needed = FullNeed * GetUpkeepMultiplier(Rule.Resource);
		const float Got = TakeFromStockpile(Rule.Resource, Needed);
		OnUpkeepApplied.Broadcast(Rule.Resource, FullNeed, Got);
		if (Got >= Needed - DispatchPrivate::Epsilon)
		{
			continue;
		}

		const float Missing01 = FMath::Clamp(1.f - Got / Needed, 0.f, 1.f);
		for (FDispatchAgentState& Agent : Crew)
		{
			if (!Agent.IsInCrew())
			{
				continue;
			}
			// Hunger weakens but never kills on its own: it makes every mission deadlier.
			Agent.Health01 = FMath::Max(0.05f, Agent.Health01 - Rule.HealthLossPerDayIfShort * Missing01);
			Agent.Stress01 = FMath::Clamp(Agent.Stress01 + Rule.StressGainPerDayIfShort * Missing01, 0.f, 1.f);
			NotifyAgentChanged(Agent.AgentId);
		}

		FRandomStream Rng = MakeRng(Day * 31 + GetTypeHash(Rule.Resource));
		SayLine(FGuid(), NAME_None, GetRadioLines()->SupplyOut, Rng, DispatchTags::Log_Alert, 0.f, NAME_None, GetRadioLines()->GetResourceName(Rule.Resource));
		PublishGameplayEvent(DispatchTags::Event_Dispatch_Supply_Out, NAME_None, FGameplayTag(), Rule.Resource);
	}
}

void UDispatchSubsystem::CheckLowSupplies()
{
	for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
	{
		if (!Rule.Resource.IsValid() || LowSupplyAlerted.Contains(Rule.Resource))
		{
			continue;
		}
		const float Days = GetDaysOfSupply(Rule.Resource);
		if (Days >= 0.f && Days < Rule.LowSupplyDays)
		{
			LowSupplyAlerted.Add(Rule.Resource);
			FRandomStream Rng = MakeRng(Day * 17 + GetTypeHash(Rule.Resource));
			SayLine(FGuid(), NAME_None, GetRadioLines()->LowSupply, Rng, DispatchTags::Log_Alert, Days, NAME_None, GetRadioLines()->GetResourceName(Rule.Resource));
			PublishGameplayEvent(DispatchTags::Event_Dispatch_Supply_Low, NAME_None, FGameplayTag(), Rule.Resource);
		}
	}
}

void UDispatchSubsystem::AddItemToStockpile(const TSoftObjectPtr<UObject>& Item, int32 Count, float Condition01)
{
	if (Item.IsNull() || Count <= 0)
	{
		return;
	}
	const float Condition = FMath::Clamp(Condition01, 0.f, 1.f);
	FDispatchStockpileItem* Line = StockpileItems.FindByPredicate([&](const FDispatchStockpileItem& L)
	{
		return L.Item == Item && FMath::IsNearlyEqual(L.Condition01, Condition, 0.01f);
	});
	if (Line)
	{
		Line->Count += Count;
	}
	else
	{
		FDispatchStockpileItem& NewLine = StockpileItems.AddDefaulted_GetRef();
		NewLine.Item = Item;
		NewLine.Count = Count;
		NewLine.Condition01 = Condition;
	}
	OnStockpileItemsChanged.Broadcast();
}

int32 UDispatchSubsystem::TakeItemFromStockpile(int32 Index, int32 Count)
{
	if (!StockpileItems.IsValidIndex(Index) || Count <= 0)
	{
		return 0;
	}
	FDispatchStockpileItem& Line = StockpileItems[Index];
	const int32 Taken = FMath::Min(Count, Line.Count);
	Line.Count -= Taken;
	if (Line.Count <= 0)
	{
		StockpileItems.RemoveAt(Index);
	}
	OnStockpileItemsChanged.Broadcast();
	return Taken;
}

#undef LOCTEXT_NAMESPACE
