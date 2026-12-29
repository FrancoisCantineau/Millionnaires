#include "TerminalsDispatchText.h"

#include "Dispatch/Core/DispatchRadioLines.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "TerminalsDispatch"

namespace TerminalsDispatchText
{
	FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}

	FText Percent(float Value01)
	{
		return FText::AsNumber(FMath::RoundToInt(FMath::Clamp(Value01, 0.f, 1.f) * 100.f));
	}

	FText ResourceName(const FGameplayTag& Resource)
	{
		if (const UDispatchRadioLines* Lines = GetDefault<UDispatchSettings>()->RadioLines.LoadSynchronous())
		{
			return Lines->GetResourceName(Resource);
		}
		FString Name = Resource.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot))
		{
			Name.RightChopInline(Dot + 1);
		}
		return FText::FromString(Name);
	}

	FText Names(const UDispatchSubsystem& Dispatch, const TArray<FName>& Agents)
	{
		TArray<FText> Parts;
		for (const FName& Id : Agents)
		{
			Parts.Add(Dispatch.GetAgentDisplayName(Id));
		}
		return FText::Join(FText::FromString(TEXT(", ")), Parts);
	}

	FText OfferName(const FDispatchMissionOffer& Offer)
	{
		return Offer.target.ZoneName.IsEmpty()
			? Offer.definition->title
			: FText::Format(LOCTEXT("OfferName", "{0} - {1}"), Offer.definition->title, Offer.target.ZoneName);
	}

	FText AgentStatus(EDispatchAgentStatus Status)
	{
		switch (Status)
		{
		case EDispatchAgentStatus::Available: return Txt(TEXT("TerminalsDispatch.Agent.Available"), LOCTEXT("AgentAvailable", "READY"));
		case EDispatchAgentStatus::OnMission: return Txt(TEXT("TerminalsDispatch.Agent.OnMission"), LOCTEXT("AgentOnMission", "OUT"));
		case EDispatchAgentStatus::Recovering: return Txt(TEXT("TerminalsDispatch.Agent.Recovering"), LOCTEXT("AgentRecovering", "IN CARE"));
		case EDispatchAgentStatus::Missing: return Txt(TEXT("TerminalsDispatch.Agent.Missing"), LOCTEXT("AgentMissing", "NO SIGNAL"));
		case EDispatchAgentStatus::Dead: return Txt(TEXT("TerminalsDispatch.Agent.Dead"), LOCTEXT("AgentDead", "DEAD"));
		case EDispatchAgentStatus::Resting: return Txt(TEXT("TerminalsDispatch.Agent.Resting"), LOCTEXT("AgentResting", "ASLEEP"));
		default: return FText::GetEmpty();
		}
	}

	FText MissionStage(EDispatchMissionState State)
	{
		switch (State)
		{
		case EDispatchMissionState::Accepted:
		case EDispatchMissionState::Traveling: return Txt(TEXT("TerminalsDispatch.Stage.Going"), LOCTEXT("StageGoing", "ON THE WAY"));
		case EDispatchMissionState::Working: return Txt(TEXT("TerminalsDispatch.Stage.Working"), LOCTEXT("StageWorking", "AT WORK"));
		case EDispatchMissionState::Returning: return Txt(TEXT("TerminalsDispatch.Stage.Returning"), LOCTEXT("StageReturning", "COMING BACK"));
		default: return FText::GetEmpty();
		}
	}

	/** Resources of the stockpile, always in the same order. */
	TArray<FGameplayTag> SortedResources(const UDispatchSubsystem& Dispatch)
	{
		TArray<FGameplayTag> Resources;
		Dispatch.GetStockpile().GetKeys(Resources);
		Resources.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });
		return Resources;
	}

	FText StoreText(const UDispatchSubsystem& Dispatch, const FGameplayTag& Resource)
	{
		const FText Amount = FText::AsNumber(FMath::RoundToInt(Dispatch.GetStockpileAmount(Resource)));
		const float Days = Dispatch.GetDaysOfSupply(Resource);
		if (Days < 0.f)
		{
			return Amount; // nobody consumes it
		}
		FNumberFormattingOptions Format;
		Format.MaximumFractionalDigits = 1;
		return FText::Format(Txt(TEXT("TerminalsDispatch.Days"), LOCTEXT("Days", "{0} ({1} DAYS)")), Amount, FText::AsNumber(Days, &Format));
	}

	FText ItemName(const UDispatchSubsystem& Dispatch, const TSoftObjectPtr<UObject>& Item)
	{
		FDispatchGearStats Stats;
		if (Dispatch.GetGearStats(Item, Stats) && !Stats.DisplayName.IsEmpty())
		{
			return Stats.DisplayName;
		}
		return FText::FromString(Item.GetAssetName());
	}

	FText HaulLine(const UDispatchSubsystem& Dispatch, const FDispatchHaulEntry& Line)
	{
		return Line.IsResource()
			? FText::Format(LOCTEXT("HaulLine", "{0} x {1}"), FText::AsNumber(FMath::RoundToInt(Line.Amount)), ResourceName(Line.Resource))
			: FText::Format(LOCTEXT("HaulLine", "{0} x {1}"), FText::AsNumber(Line.Count), ItemName(Dispatch, Line.Item));
	}

	FText GearSummary(const FDispatchGearStats& Stats)
	{
		TArray<FText> Parts;
		if (Stats.CombatPower01 > 0.f)
		{
			Parts.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Gear.Combat"), LOCTEXT("GearCombat", "FIREPOWER {0}")), Percent(Stats.CombatPower01)));
		}
		if (Stats.Protection01 > 0.f)
		{
			Parts.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Gear.Protection"), LOCTEXT("GearProtection", "PROTECTION {0} %")), Percent(Stats.Protection01)));
		}
		if (Stats.CarryBonus > 0.f)
		{
			Parts.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Gear.Carry"), LOCTEXT("GearCarry", "CARRIES {0} MORE")), FText::AsNumber(FMath::RoundToInt(Stats.CarryBonus))));
		}
		for (const TPair<EDispatchMissionSkill, int32>& Skill : Stats.SkillBonus10)
		{
			if (Skill.Value != 0)
			{
				Parts.Add(FText::Format(LOCTEXT("GearSkill", "{0} {1}"), SkillName(Skill.Key), Signed(Skill.Value)));
			}
		}
		if (!FMath::IsNearlyZero(Stats.SuccessBonus01))
		{
			Parts.Add(FText::Format(Txt(TEXT("TerminalsDispatch.Gear.Success"), LOCTEXT("GearSuccess", "CHANCE {0} %")), Signed(FMath::RoundToInt(Stats.SuccessBonus01 * 100.f))));
		}
		return FText::Join(FText::FromString(TEXT(" - ")), Parts);
	}

	FText Signed(int32 Value)
	{
		return FText::FromString(FString::Printf(TEXT("%+d"), Value));
	}

	FText SkillName(EDispatchMissionSkill Skill)
	{
		const UEnum* Enum = StaticEnum<EDispatchMissionSkill>();
		const FString Name = Enum->GetNameStringByValue(static_cast<int64>(Skill));
		return Txt(*(TEXT("TerminalsDispatch.Skill.") + Name), FText::FromString(Name));
	}

	FText Outcome(EDispatchMissionOutcome Value)
	{
		switch (Value)
		{
		case EDispatchMissionOutcome::Success: return Txt(TEXT("TerminalsDispatch.Outcome.Success"), LOCTEXT("OutcomeSuccess", "DONE"));
		case EDispatchMissionOutcome::Partial: return Txt(TEXT("TerminalsDispatch.Outcome.Partial"), LOCTEXT("OutcomePartial", "HALF DONE"));
		case EDispatchMissionOutcome::Failure: return Txt(TEXT("TerminalsDispatch.Outcome.Failure"), LOCTEXT("OutcomeFailure", "FAILED"));
		case EDispatchMissionOutcome::Wipeout: return Txt(TEXT("TerminalsDispatch.Outcome.Wipeout"), LOCTEXT("OutcomeWipeout", "NOBODY CAME BACK"));
		default: return FText::GetEmpty();
		}
	}

	TArray<FName> PickBestTeam(const UDispatchSubsystem& Dispatch, const FDispatchMissionOffer& Offer, float& OutChance01)
	{
		TArray<FName> Picked;
		OutChance01 = 0.f;
		if (!Offer.definition || Offer.missionMode == EDispatchMissionMode::FPS)
		{
			return Picked;
		}
		const FDispatchMissionSuccessModel& Model = Offer.definition->successModel;
		const int32 MinAgents = FMath::Max(1, Model.minAgents);
		const int32 MaxAgents = FMath::Max(MinAgents, Model.maxAgents);
		TArray<FName> Pool = Dispatch.GetAvailableAgents();
		while (Pool.Num() > 0 && Picked.Num() < MaxAgents)
		{
			int32 Best = INDEX_NONE;
			float BestChance = -1.f;
			for (int32 Index = 0; Index < Pool.Num(); ++Index)
			{
				TArray<FName> Team = Picked;
				Team.Add(Pool[Index]);
				float Chance = 0.f;
				FDispatchMissionSuccessBreakdown Breakdown;
				if (Dispatch.ComputeOfferSuccessChance(Offer.offerId, Team, Chance, Breakdown) && Chance > BestChance)
				{
					BestChance = Chance;
					Best = Index;
				}
			}
			// Past the minimum, one more person at risk must be worth it.
			const float MinGain01 = 0.03f;
			if (Best == INDEX_NONE || (Picked.Num() >= MinAgents && BestChance < OutChance01 + MinGain01))
			{
				break;
			}
			Picked.Add(Pool[Best]);
			OutChance01 = BestChance;
			Pool.RemoveAt(Best);
		}
		if (Picked.Num() < MinAgents)
		{
			Picked.Reset();
			OutChance01 = 0.f;
		}
		return Picked;
	}
}

#undef LOCTEXT_NAMESPACE
