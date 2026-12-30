// UDispatchSubsystem: Mission offers and success chance.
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
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Dispatch"

// =============================================================================================
// Offers

void UDispatchSubsystem::AddMissionDefinitions(const TArray<UDispatchMissionDefinition*>& InDefinitions)
{
	for (UDispatchMissionDefinition* Def : InDefinitions)
	{
		if (Def)
		{
			Definitions.AddUnique(Def);
		}
	}
}

TArray<UDispatchMissionDefinition*> UDispatchSubsystem::GetMissionDefinitions() const
{
	TArray<UDispatchMissionDefinition*> Result;
	for (const TObjectPtr<UDispatchMissionDefinition>& Def : Definitions)
	{
		Result.Add(Def.Get());
	}
	return Result;
}

bool UDispatchSubsystem::TryGetOffer(const FGuid& OfferId, FDispatchMissionOffer& OutOffer) const
{
	if (const FDispatchMissionOffer* Found = Offers.FindByPredicate([&](const FDispatchMissionOffer& O) { return O.offerId == OfferId; }))
	{
		OutOffer = *Found;
		return true;
	}
	return false;
}

void UDispatchSubsystem::SetOfferSpawning(bool bAuto, const FVector2D& IntervalRangeSec)
{
	bAutoSpawnOffers = bAuto;
	OfferIntervalRangeSec = IntervalRangeSec;
	ScheduleNextOffer();
}

void UDispatchSubsystem::SetOfferPresentation(const FGuid& OfferId, ADispatchMissionSiteActor* Site, const FVector& WorldLocation)
{
	if (FDispatchMissionOffer* Offer = Offers.FindByPredicate([&](const FDispatchMissionOffer& O) { return O.offerId == OfferId; }))
	{
		Offer->locationActor = Site;
		Offer->worldLocation = WorldLocation;
	}
}

FRandomStream UDispatchSubsystem::MakeRng(int32 Salt) const
{
	return FRandomStream(HashCombine(GetTypeHash(RunSeed), GetTypeHash(Salt ^ (OfferCounter * 7919) ^ FMath::FloorToInt(ElapsedSeconds * 10.0))));
}

void UDispatchSubsystem::ScheduleNextOffer()
{
	FRandomStream Rng = MakeRng(4242);
	TimeUntilNextOffer = DispatchPrivate::RandIn(Rng, OfferIntervalRangeSec.X, OfferIntervalRangeSec.Y);
}

TArray<FGameplayTag> UDispatchSubsystem::GetBusyZones() const
{
	TArray<FGameplayTag> Busy;
	for (const FDispatchMissionOffer& Offer : Offers)
	{
		if (Offer.target.Zone.IsValid())
		{
			Busy.AddUnique(Offer.target.Zone);
		}
	}
	for (const FDispatchActiveMission& Mission : Missions)
	{
		if (!Mission.IsFinished() && Mission.target.Zone.IsValid())
		{
			Busy.AddUnique(Mission.target.Zone);
		}
	}
	return Busy;
}

float UDispatchSubsystem::GetOfferWeight(const UDispatchMissionDefinition* Definition) const
{
	if (!Definition)
	{
		return 0.f;
	}
	float Weight = Definition->offerWeight;
	if (Definition->haulResource.IsValid())
	{
		for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
		{
			if (Definition->haulResource.MatchesTag(Rule.Resource) || Rule.Resource.MatchesTag(Definition->haulResource))
			{
				const float Days = GetDaysOfSupply(Rule.Resource);
				if (Days >= 0.f && Days < Rule.LowSupplyDays)
				{
					Weight *= GetDefault<UDispatchSettings>()->NeedOfferWeightMultiplier;
					break;
				}
			}
		}
	}
	return Weight;
}

FDispatchMissionDifficulty UDispatchSubsystem::RollDifficulty(const UDispatchMissionDefinition* Definition, FRandomStream& Rng) const
{
	FDispatchMissionDifficulty D;
	if (!Definition)
	{
		return D;
	}
	auto Roll = [&Rng](const FIntPoint& Range)
	{
		return FMath::Clamp(Rng.RandRange(FMath::Min(Range.X, Range.Y), FMath::Max(Range.X, Range.Y)), 0, 10);
	};
	D.monsterChance10 = Roll(Definition->monsterChanceRange10);
	D.lootChance10 = Roll(Definition->lootChanceRange10);
	D.complicationChance10 = Roll(Definition->complicationChanceRange10);
	return D;
}

bool UDispatchSubsystem::BuildOffer(UDispatchMissionDefinition* Definition, int32 Seed, bool bRequestedByPlayer, FDispatchMissionOffer& OutOffer, FText* OutReason)
{
	if (!Definition)
	{
		return false;
	}

	FDispatchMissionTarget Target;
	if (!ZoneService || !ZoneService->ResolveTarget(Definition, GetBusyZones(), Seed, Target))
	{
		if (OutReason)
		{
			*OutReason = Definition->haulResource.IsValid()
				? FText::Format(GameText::Get(TEXT("Dispatch.Why.NoZoneWith"), LOCTEXT("NoZoneWith", "No known place still has {0} (or the team is already there).")), GetRadioLines()->GetResourceName(Definition->haulResource))
				: GameText::Get(TEXT("Dispatch.Why.NoZone"), LOCTEXT("NoZone", "No place available for this mission right now."));
		}
		return false;
	}

	FRandomStream Rng(Seed);
	OutOffer = FDispatchMissionOffer();
	OutOffer.offerId = FGuid::NewGuid();
	OutOffer.definition = Definition;
	OutOffer.missionMode = Definition->missionMode;
	OutOffer.missionLocation = Definition->missionLocation;
	OutOffer.target = Target;
	OutOffer.difficulty = RollDifficulty(Definition, Rng);
	// A dangerous zone shows on the monster bar.
	OutOffer.difficulty.monsterChance10 = FMath::Clamp(OutOffer.difficulty.monsterChance10 + FMath::RoundToInt(Target.Danger01 * 3.f), 0, 10);
	OutOffer.dayCreated = Day;
	OutOffer.seed = Rng.RandRange(0, 999999);
	OutOffer.bRequestedByPlayer = bRequestedByPlayer;

	const float MinTL = FMath::Max(1.f, Definition->offerTimeLimitMinSec);
	const float MaxTL = FMath::Max(1.f, Definition->offerTimeLimitMaxSec);
	OutOffer.timeLimitSec = DispatchPrivate::RandIn(Rng, MinTL, MaxTL) * (bRequestedByPlayer ? 2.f : 1.f);
	OutOffer.timeRemainingSec = OutOffer.timeLimitSec;

	FVector Location;
	if (Target.Zone.IsValid() && ZoneService->GetZoneWorldLocation(Target.Zone, Location))
	{
		OutOffer.worldLocation = Location;
	}
	return true;
}

void UDispatchSubsystem::AddOffer(const FDispatchMissionOffer& Offer)
{
	Offers.Add(Offer);
	const FGuid Id = Offer.offerId;
	const FGameplayTag Zone = Offer.target.Zone;
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Offer %s: %s -> %s (%s)"), *Id.ToString(), *GetNameSafe(Offer.definition), *Zone.ToString(), *Offer.target.Resource.ToString());
	OnOfferAdded.Broadcast(Id);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Offer_Added, NAME_None, Zone);
}

void UDispatchSubsystem::GenerateOffer()
{
	++OfferCounter;

	// Candidates and their weight.
	TArray<UDispatchMissionDefinition*> Pool;
	TArray<float> Weights;
	for (const TObjectPtr<UDispatchMissionDefinition>& DefPtr : Definitions)
	{
		UDispatchMissionDefinition* Def = DefPtr.Get();
		if (!Def || Def->bScriptOnly || Def->minDay > Day)
		{
			continue;
		}
		if (!Def->bRepeatable && CompletedOnce.Contains(TSoftObjectPtr<UDispatchMissionDefinition>(Def)))
		{
			continue;
		}
		if (IsScoutingKnownPlace(Def))
		{
			continue; // the player got there first
		}
		int32 Running = 0;
		for (const FDispatchMissionOffer& O : Offers)
		{
			Running += (O.definition == Def) ? 1 : 0;
		}
		for (const FDispatchActiveMission& M : Missions)
		{
			Running += (!M.IsFinished() && M.definition == Def) ? 1 : 0;
		}
		if (Running >= Def->maxConcurrent)
		{
			continue;
		}
		const float W = GetOfferWeight(Def);
		if (W > 0.f)
		{
			Pool.Add(Def);
			Weights.Add(W);
		}
	}

	FRandomStream Rng = MakeRng(OfferCounter * 1543);
	while (Pool.Num() > 0)
	{
		float Sum = 0.f;
		for (const float W : Weights)
		{
			Sum += W;
		}
		float Pick = Rng.FRand() * Sum;
		int32 Index = 0;
		for (; Index < Weights.Num() - 1; ++Index)
		{
			Pick -= Weights[Index];
			if (Pick <= 0.f)
			{
				break;
			}
		}

		FDispatchMissionOffer Offer;
		if (BuildOffer(Pool[Index], Rng.RandHelper(MAX_int32), /*bRequestedByPlayer*/ false, Offer))
		{
			AddOffer(Offer);
			return;
		}
		Pool.RemoveAt(Index);
		Weights.RemoveAt(Index);
	}
	UE_LOG(LogDispatch, Verbose, TEXT("[Dispatch] No offer possible right now."));
}

FGuid UDispatchSubsystem::CreateOffer(UDispatchMissionDefinition* Definition, bool bRequestedByPlayer)
{
	++OfferCounter;
	FDispatchMissionOffer Offer;
	FRandomStream Rng = MakeRng(OfferCounter * 613);
	if (!BuildOffer(Definition, Rng.RandHelper(MAX_int32), bRequestedByPlayer, Offer))
	{
		return FGuid();
	}
	AddOffer(Offer);
	return Offer.offerId;
}

FGuid UDispatchSubsystem::CreateOfferInZone(UDispatchMissionDefinition* Definition, FGameplayTag Zone, bool bRequestedByPlayer)
{
	if (!Definition || !Zone.IsValid())
	{
		return CreateOffer(Definition, bRequestedByPlayer);
	}
	// The zone service reads targetZone: aim it at Zone for the time of this one build only.
	TGuardValue<FGameplayTag> AimedAt(Definition->targetZone, Zone);
	return CreateOffer(Definition, bRequestedByPlayer);
}

bool UDispatchSubsystem::CanRequestResource(FGameplayTag Resource) const
{
	return Resource.IsValid() && Definitions.ContainsByPredicate([&Resource](const TObjectPtr<UDispatchMissionDefinition>& Def)
	{
		return Def && Def->bRequestable && Def->haulResource.IsValid() && (Def->haulResource.MatchesTag(Resource) || Resource.MatchesTag(Def->haulResource));
	});
}

FGuid UDispatchSubsystem::RequestMissionForResource(FGameplayTag Resource, FText& OutReason)
{
	OutReason = FText::GetEmpty();
	if (!Resource.IsValid())
	{
		OutReason = GameText::Get(TEXT("Dispatch.Why.NoResource"), LOCTEXT("NoResource", "Nothing asked."));
		return FGuid();
	}

	// Already on the board?
	for (const FDispatchMissionOffer& Offer : Offers)
	{
		if (Offer.target.Resource.IsValid() && Offer.target.Resource.MatchesTag(Resource))
		{
			return Offer.offerId;
		}
	}

	TArray<UDispatchMissionDefinition*> Candidates;
	for (const TObjectPtr<UDispatchMissionDefinition>& DefPtr : Definitions)
	{
		UDispatchMissionDefinition* Def = DefPtr.Get();
		if (Def && Def->bRequestable && Def->minDay <= Day && Def->haulResource.IsValid()
			&& (Def->haulResource.MatchesTag(Resource) || Resource.MatchesTag(Def->haulResource)))
		{
			Candidates.Add(Def);
		}
	}
	if (Candidates.Num() == 0)
	{
		OutReason = FText::Format(GameText::Get(TEXT("Dispatch.Why.NoMissionFor"), LOCTEXT("NoMissionFor", "No mission brings back {0}.")), GetRadioLines()->GetResourceName(Resource));
		return FGuid();
	}
	Candidates.Sort([](const UDispatchMissionDefinition& A, const UDispatchMissionDefinition& B) { return A.offerWeight > B.offerWeight; });

	for (UDispatchMissionDefinition* Def : Candidates)
	{
		++OfferCounter;
		FRandomStream Rng = MakeRng(OfferCounter * 211);
		FDispatchMissionOffer Offer;
		if (BuildOffer(Def, Rng.RandHelper(MAX_int32), /*bRequestedByPlayer*/ true, Offer, &OutReason))
		{
			AddOffer(Offer);
			return Offer.offerId;
		}
	}
	return FGuid();
}

bool UDispatchSubsystem::DeclineOffer(const FGuid& OfferId)
{
	const int32 Removed = Offers.RemoveAll([&](const FDispatchMissionOffer& O) { return O.offerId == OfferId; });
	if (Removed > 0)
	{
		OnOfferRemoved.Broadcast(OfferId);
		return true;
	}
	return false;
}

void UDispatchSubsystem::TickOffers(float DeltaSeconds)
{
	TArray<FGuid> Expired;
	for (FDispatchMissionOffer& Offer : Offers)
	{
		Offer.timeRemainingSec -= DeltaSeconds;
		if (Offer.timeRemainingSec <= 0.f)
		{
			Expired.Add(Offer.offerId);
		}
	}
	for (const FGuid& Id : Expired)
	{
		Offers.RemoveAll([&](const FDispatchMissionOffer& O) { return O.offerId == Id; });
		OnOfferExpired.Broadcast(Id);
		OnOfferRemoved.Broadcast(Id);
	}

	if (!bAutoSpawnOffers)
	{
		return;
	}
	TimeUntilNextOffer -= DeltaSeconds;
	if (TimeUntilNextOffer <= 0.f)
	{
		// Script-only offers (repairs, purges) don't take the place of the regular missions: during a
		// crisis they would fill the board and the ship would never be offered food again.
		int32 RegularOffers = 0;
		for (const FDispatchMissionOffer& Offer : Offers)
		{
			RegularOffers += (Offer.definition && Offer.definition->bScriptOnly) ? 0 : 1;
		}
		if (RegularOffers < GetDefault<UDispatchSettings>()->MaxOpenOffers)
		{
			GenerateOffer();
		}
		ScheduleNextOffer();
	}
}

// =============================================================================================
// Success

float UDispatchSubsystem::ComputeSuccessChance(const UDispatchMissionDefinition* Definition, const FDispatchMissionDifficulty& Difficulty, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, FDispatchMissionSuccessBreakdown& OutBreakdown) const
{
	OutBreakdown = FDispatchMissionSuccessBreakdown();
	if (!Definition)
	{
		return 0.f;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const FDispatchMissionSuccessModel& Model = Definition->successModel;

	auto AddTerm = [&OutBreakdown](const FText& Label, float Value)
	{
		if (!FMath::IsNearlyZero(Value, 0.001f))
		{
			FDispatchChanceTerm& Term = OutBreakdown.terms.AddDefaulted_GetRef();
			Term.Label = Label;
			Term.Value01 = Value;
		}
	};

	OutBreakdown.baseChance01 = FMath::Clamp(Model.baseSuccessChance01, 0.f, 1.f);
	AddTerm(GameText::Get(TEXT("Dispatch.TermBase"), LOCTEXT("TermBase", "Base")), OutBreakdown.baseChance01);

	int32 PenaltyValue10 = 0;
	switch (Model.difficultyPenaltyMetric)
	{
	case EDispatchMissionDifficultyMetric::MonsterChance: PenaltyValue10 = Difficulty.monsterChance10; break;
	case EDispatchMissionDifficultyMetric::LootChance: PenaltyValue10 = Difficulty.lootChance10; break;
	case EDispatchMissionDifficultyMetric::ComplicationChance: PenaltyValue10 = Difficulty.complicationChance10; break;
	default: break;
	}
	OutBreakdown.difficultyPenalty01 = FMath::Max(0.f, PenaltyValue10 * FMath::Max(0.f, Model.difficultyPenaltyPerPoint10));
	AddTerm(GameText::Get(TEXT("Dispatch.TermDifficulty"), LOCTEXT("TermDifficulty", "Difficulty")), -OutBreakdown.difficultyPenalty01);

	TMap<EDispatchMissionSkill, float> Weights = Model.skillWeights;
	if (Weights.Num() == 0)
	{
		Weights.Add(EDispatchMissionSkill::Combat, 1.f);
	}
	float WeightSum = 0.f;
	for (const TPair<EDispatchMissionSkill, float>& W : Weights)
	{
		WeightSum += FMath::Max(0.f, W.Value);
	}
	WeightSum = FMath::Max(WeightSum, DispatchPrivate::Epsilon);

	float StressSum = 0.f, FatigueSum = 0.f, WoundSum = 0.f;
	int32 Counted = 0;
	for (const FName& Id : AgentIds)
	{
		const FDispatchAgentState* Agent = FindAgent(Id);
		const UDispatchAgentProfile* Profile = Agent ? Agent->Profile.LoadSynchronous() : nullptr;
		if (!Agent || !Profile)
		{
			continue;
		}
		++Counted;

		float WeightedSkill10 = 0.f;
		for (const TPair<EDispatchMissionSkill, float>& W : Weights)
		{
			WeightedSkill10 += GetEffectiveSkill10(Id, W.Key) * FMath::Max(0.f, W.Value);
		}
		WeightedSkill10 /= WeightSum;
		OutBreakdown.skillBonus01 += WeightedSkill10 * FMath::Max(0.f, Model.perSkillPoint10ToChance01);

		const float Affinity = Profile->GetLocationAffinityMultiplier(Definition->missionLocation);
		OutBreakdown.affinityBonus01 += (Affinity - 1.f) * FMath::Max(0.f, Model.affinityBonusWeight);

		const FDispatchGearStats Gear = GetAgentGearTotals(Id);
		OutBreakdown.equipmentBonus01 += Profile->EquipmentBonus01 * FMath::Max(0.f, Model.equipmentBonusWeight) + Profile->FlatSuccessBonus01;
		OutBreakdown.equipmentBonus01 += Gear.SuccessBonus01 * FMath::Max(0.f, Model.equipmentBonusWeight);

		StressSum += Agent->Stress01;
		FatigueSum += Agent->Fatigue01;
		WoundSum += 1.f - Agent->Health01;
	}

	AddTerm(GameText::Get(TEXT("Dispatch.TermSkills"), LOCTEXT("TermSkills", "Skills")), OutBreakdown.skillBonus01);
	AddTerm(GameText::Get(TEXT("Dispatch.TermAffinity"), LOCTEXT("TermAffinity", "Knows the place")), OutBreakdown.affinityBonus01);
	AddTerm(GameText::Get(TEXT("Dispatch.TermGear"), LOCTEXT("TermGear", "Gear")), OutBreakdown.equipmentBonus01);

	float TeamBonus = 0.f;
	if (Counted > 1)
	{
		TeamBonus = (Counted - 1) * Settings->TeamSizeBonusPerExtraAgent;
		AddTerm(GameText::Get(TEXT("Dispatch.TermTeam"), LOCTEXT("TermTeam", "Team size")), TeamBonus);
	}

	if (Counted > 0)
	{
		OutBreakdown.conditionPenalty01 = (StressSum / Counted) * Settings->StressPenaltyWeight
			+ (FatigueSum / Counted) * Settings->FatiguePenaltyWeight
			+ (WoundSum / Counted) * Settings->WoundPenaltyWeight;
		AddTerm(GameText::Get(TEXT("Dispatch.TermCondition"), LOCTEXT("TermCondition", "Fear, fatigue, wounds")), -OutBreakdown.conditionPenalty01);
	}

	const float Danger = ZoneService ? ZoneService->GetZoneDanger(Target) : Target.Danger01;
	OutBreakdown.zoneDangerPenalty01 = FMath::Clamp(Danger, 0.f, 1.f) * Settings->ZoneDangerPenaltyWeight;
	AddTerm(GameText::Get(TEXT("Dispatch.TermDanger"), LOCTEXT("TermDanger", "Zone danger")), -OutBreakdown.zoneDangerPenalty01);

	float CrewModifier = 0.f;
	for (const TPair<FName, TPair<FText, float>>& Pair : CrewSuccessModifiers)
	{
		CrewModifier += Pair.Value.Value;
		AddTerm(Pair.Value.Key, Pair.Value.Value);
	}

	if (CrewService && Counted > 0)
	{
		TArray<FDispatchChanceTerm> CrewTerms;
		CrewService->GetChanceTerms(Definition, Target, AgentIds, CrewTerms);
		for (const FDispatchChanceTerm& Term : CrewTerms)
		{
			CrewModifier += Term.Value01;
			AddTerm(Term.Label, Term.Value01);
		}
	}

	const float Raw = OutBreakdown.baseChance01 + OutBreakdown.skillBonus01 + OutBreakdown.affinityBonus01 + OutBreakdown.equipmentBonus01 + TeamBonus + CrewModifier
		- OutBreakdown.difficultyPenalty01 - OutBreakdown.conditionPenalty01 - OutBreakdown.zoneDangerPenalty01;
	OutBreakdown.finalChance01 = FMath::Clamp(Raw, FMath::Min(Model.clampMin01, Model.clampMax01), FMath::Max(Model.clampMin01, Model.clampMax01));
	return OutBreakdown.finalChance01;
}

bool UDispatchSubsystem::ComputeOfferSuccessChance(const FGuid& OfferId, const TArray<FName>& AgentIds, float& OutChance01, FDispatchMissionSuccessBreakdown& OutBreakdown) const
{
	OutChance01 = 0.f;
	FDispatchMissionOffer Offer;
	if (!TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		OutBreakdown = FDispatchMissionSuccessBreakdown();
		return false;
	}
	OutChance01 = ComputeSuccessChance(Offer.definition, Offer.difficulty, Offer.target, AgentIds, OutBreakdown);
	return true;
}

#undef LOCTEXT_NAMESPACE
