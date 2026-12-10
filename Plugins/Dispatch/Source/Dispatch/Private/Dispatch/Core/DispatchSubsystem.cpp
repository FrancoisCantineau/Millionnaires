#include "Dispatch/Core/DispatchSubsystem.h"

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

namespace DispatchPrivate
{
	static constexpr float Epsilon = KINDA_SMALL_NUMBER;
	/** Finished missions stay visible this long (map highlight, UI) before being dropped. */
	static constexpr double FinishedMissionLingerSec = 20.0;
	/** Crew healing / stress recovery is integrated at this step. */
	static constexpr float CrewTickStepSec = 1.f;
	static constexpr int32 MaxMissionLog = 60;

	static float RandIn(FRandomStream& Rng, float A, float B)
	{
		const float Lo = FMath::Min(A, B);
		const float Hi = FMath::Max(A, B);
		return FMath::IsNearlyEqual(Lo, Hi) ? Lo : Rng.FRandRange(Lo, Hi);
	}

	static float OutcomeHaulMultiplier(EDispatchMissionOutcome Outcome, const UDispatchSettings* Settings)
	{
		switch (Outcome)
		{
		case EDispatchMissionOutcome::Success: return 1.f;
		case EDispatchMissionOutcome::Partial: return Settings->PartialHaulMultiplier;
		default: return 0.f;
		}
	}
}

// =============================================================================================
// Lifecycle

void UDispatchSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	ZoneService = NewObject<UDispatchZoneService>(this);
	ZoneService->Dispatch = this;
	LoadoutService = NewObject<UDispatchLoadoutService>(this);
	LoadoutService->Dispatch = this;

	LoadSettingsContent();
	StartNewRun();

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Dispatch"), this);
	}
	ListenToRecruitEvents();
	bInitialized = true;
}

void UDispatchSubsystem::ListenToRecruitEvents()
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	for (const FName& TagName : GetDefault<UDispatchSettings>()->RecruitEventTags)
	{
		// Unknown tag = the plugin that sends it is disabled: nothing to listen to.
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TagName, /*ErrorIfNotFound*/ false);
		if (!Tag.IsValid())
		{
			continue;
		}
		TWeakObjectPtr<UDispatchSubsystem> WeakThis(this);
		Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext& Context)
		{
			UDispatchSubsystem* Self = WeakThis.Get();
			UDispatchAgentProfile* Profile = Cast<UDispatchAgentProfile>(Context.Payload.Get());
			if (Self && Profile)
			{
				Self->RecruitAgent(Profile);
			}
		});
		UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Hires crew on %s."), *Tag.ToString());
	}
}

void UDispatchSubsystem::Deinitialize()
{
	bInitialized = false;
	AgentPawns.Reset();
	Super::Deinitialize();
}

UDispatchSubsystem* UDispatchSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UDispatchSubsystem>() : nullptr;
}

TStatId UDispatchSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDispatchSubsystem, STATGROUP_Tickables);
}

ETickableTickType UDispatchSubsystem::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UDispatchSubsystem::IsTickable() const
{
	return bInitialized && !IsPaused();
}

UWorld* UDispatchSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void UDispatchSubsystem::Tick(float DeltaTime)
{
	if (DeltaTime > 0.f)
	{
		Simulate(DeltaTime);
	}
}

void UDispatchSubsystem::LoadSettingsContent()
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	for (const TSoftObjectPtr<UDispatchMissionDefinition>& Soft : Settings->MissionDefinitions)
	{
		if (UDispatchMissionDefinition* Def = Soft.LoadSynchronous())
		{
			Definitions.AddUnique(Def);
		}
	}

	RadioLines = Settings->RadioLines.LoadSynchronous();
	if (!RadioLines)
	{
		RadioLines = NewObject<UDispatchRadioLines>(this, TEXT("DefaultRadioLines"));
	}
	else
	{
		// Never edit the asset itself: work on a copy so the defaults do not end up saved in it.
		RadioLines = DuplicateObject<UDispatchRadioLines>(RadioLines, this);
	}
	RadioLines->FillMissingWithDefaults();
}

void UDispatchSubsystem::ResetRuntime()
{
	Crew.Reset();
	Offers.Reset();
	Missions.Reset();
	Reports.Reset();
	RadioLog.Reset();
	StockpileResources.Reset();
	StockpileItems.Reset();
	CompletedOnce.Reset();
	PauseReasons.Reset();
	LowSupplyAlerted.Reset();
	ElapsedSeconds = 0.0;
	Day = 1;
	OfferCounter = 0;
	CrewTickAccumulator = 0.f;
}

void UDispatchSubsystem::StartNewRun()
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	ResetRuntime();
	bAutoSpawnOffers = Settings->bAutoSpawnOffers;
	OfferIntervalRangeSec = Settings->OfferIntervalRangeSec;
	RunSeed = FMath::Rand();

	for (const TSoftObjectPtr<UDispatchAgentProfile>& Soft : Settings->StartingCrew)
	{
		if (UDispatchAgentProfile* Profile = Soft.LoadSynchronous())
		{
			RegisterAgentProfile(Profile, Profile->bInCrewAtStart);
		}
	}

	// Bodies already in the level keep their crew member.
	for (const TPair<FName, TWeakObjectPtr<APawn>>& Pair : AgentPawns)
	{
		if (const APawn* Pawn = Pair.Value.Get())
		{
			if (const UDispatchAgentComponent* Agent = Pawn->FindComponentByClass<UDispatchAgentComponent>())
			{
				if (UDispatchAgentProfile* Profile = Agent->GetProfile())
				{
					RegisterAgentProfile(Profile, Agent->JoinsCrewOnBeginPlay());
				}
			}
		}
	}

	StockpileItems = Settings->StartingArmory;
	StockpileItems.RemoveAll([](const FDispatchStockpileItem& Line) { return Line.Item.IsNull() || Line.Count <= 0; });
	StockpileResources = Settings->StartingStockpile;
	if (StockpileResources.Num() == 0)
	{
		StockpileResources.Add(DispatchTags::Resource_Food, 8.f);
	}

	ScheduleNextOffer();
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] New run: %d crew, %d mission definitions."), Crew.Num(), Definitions.Num());
	OnRestored.Broadcast();
}

// =============================================================================================
// Time

void UDispatchSubsystem::Simulate(float DeltaSeconds)
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	ElapsedSeconds += DeltaSeconds;

	if (!bExternalDay)
	{
		const int32 NewDay = 1 + FMath::FloorToInt(ElapsedSeconds / FMath::Max(60.f, Settings->SecondsPerDay));
		if (NewDay > Day)
		{
			const int32 Passed = NewDay - Day;
			Day = NewDay;
			OnNewDay(Passed);
		}
	}

	TickOffers(DeltaSeconds);
	TickMissions(DeltaSeconds);

	CrewTickAccumulator += DeltaSeconds;
	if (CrewTickAccumulator >= DispatchPrivate::CrewTickStepSec)
	{
		TickCrew(CrewTickAccumulator);
		CrewTickAccumulator = 0.f;
	}
}

void UDispatchSubsystem::AdvanceTime(float Seconds)
{
	// Small steps so events and stage changes keep their order.
	float Remaining = FMath::Max(0.f, Seconds);
	while (Remaining > DispatchPrivate::Epsilon)
	{
		const float Step = FMath::Min(1.f, Remaining);
		Simulate(Step);
		Remaining -= Step;
	}
}

void UDispatchSubsystem::SetDayFromExternalClock(int32 NewDay)
{
	bExternalDay = true;
	if (NewDay > Day)
	{
		const int32 Passed = NewDay - Day;
		Day = NewDay;
		OnNewDay(Passed);
	}
	else
	{
		Day = FMath::Max(1, NewDay);
	}
}

void UDispatchSubsystem::SetPaused(FName Reason, bool bPaused)
{
	const bool bWasPaused = IsPaused();
	if (bPaused)
	{
		PauseReasons.Add(Reason);
	}
	else
	{
		PauseReasons.Remove(Reason);
	}
	if (bWasPaused != IsPaused())
	{
		OnPausedChanged.Broadcast(IsPaused());
	}
}

void UDispatchSubsystem::OnNewDay(int32 DaysPassed)
{
	for (int32 i = 0; i < DaysPassed; ++i)
	{
		ApplyUpkeep();
	}
	if (ZoneService)
	{
		ZoneService->OnDaysPassed(static_cast<float>(DaysPassed));
	}
	CheckLowSupplies();
	OnDayChanged.Broadcast(Day);
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Day %d"), Day);
}

// =============================================================================================
// Crew

FDispatchAgentState* UDispatchSubsystem::FindAgent(FName AgentId)
{
	return AgentId.IsNone() ? nullptr : Crew.FindByPredicate([AgentId](const FDispatchAgentState& A) { return A.AgentId == AgentId; });
}

const FDispatchAgentState* UDispatchSubsystem::FindAgent(FName AgentId) const
{
	return AgentId.IsNone() ? nullptr : Crew.FindByPredicate([AgentId](const FDispatchAgentState& A) { return A.AgentId == AgentId; });
}

FName UDispatchSubsystem::RegisterAgentProfile(UDispatchAgentProfile* Profile, bool bInCrew)
{
	if (!Profile)
	{
		return NAME_None;
	}
	const FName Id = Profile->GetAgentIdOrName();
	if (FDispatchAgentState* Existing = FindAgent(Id))
	{
		if (bInCrew && Existing->Status == EDispatchAgentStatus::NotRecruited)
		{
			SetAgentStatus(*Existing, EDispatchAgentStatus::Available);
		}
		return Id;
	}

	FDispatchAgentState& State = Crew.AddDefaulted_GetRef();
	State.AgentId = Id;
	State.Profile = Profile;
	State.Status = bInCrew ? EDispatchAgentStatus::Available : EDispatchAgentStatus::NotRecruited;
	State.Loadout = Profile->StartingLoadout;
	NotifyAgentChanged(Id);
	return Id;
}

FName UDispatchSubsystem::RecruitAgent(UDispatchAgentProfile* Profile)
{
	if (!Profile)
	{
		return NAME_None;
	}
	const FName Id = RegisterAgentProfile(Profile, /*bInCrew*/ false);
	FDispatchAgentState* Agent = FindAgent(Id);
	if (!Agent || Agent->IsInCrew())
	{
		return Id;
	}
	if (Agent->Status == EDispatchAgentStatus::Dead)
	{
		return NAME_None;
	}

	Agent->CurrentMissionId.Invalidate();
	Agent->Health01 = FMath::Max(Agent->Health01, 0.3f);
	SetAgentStatus(*Agent, Agent->Health01 < GetDefault<UDispatchSettings>()->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available);

	FRandomStream Rng = MakeRng(Crew.Num() * 13);
	SayLine(FGuid(), NAME_None, GetRadioLines()->Recruited, Rng, DispatchTags::Log_System, 0.f, Id);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Recruited, Id, FGameplayTag());
	return Id;
}

bool UDispatchSubsystem::GetAgentState(FName AgentId, FDispatchAgentState& OutState) const
{
	if (const FDispatchAgentState* Agent = FindAgent(AgentId))
	{
		OutState = *Agent;
		return true;
	}
	OutState = FDispatchAgentState();
	return false;
}

UDispatchAgentProfile* UDispatchSubsystem::GetAgentProfile(FName AgentId) const
{
	const FDispatchAgentState* Agent = FindAgent(AgentId);
	return Agent ? Agent->Profile.LoadSynchronous() : nullptr;
}

FText UDispatchSubsystem::GetAgentDisplayName(FName AgentId) const
{
	if (AgentId.IsNone())
	{
		return LOCTEXT("ControlRoom", "Control room");
	}
	if (const UDispatchAgentProfile* Profile = GetAgentProfile(AgentId))
	{
		return Profile->GetDisplayNameOrId();
	}
	return FText::FromName(AgentId);
}

bool UDispatchSubsystem::CanAgentGo(FName AgentId, FText& OutReason) const
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent)
	{
		OutReason = LOCTEXT("UnknownAgent", "Unknown crew member.");
		return false;
	}
	switch (Agent->Status)
	{
	case EDispatchAgentStatus::OnMission: OutReason = LOCTEXT("OnMission", "Out on a mission."); return false;
	case EDispatchAgentStatus::Recovering: OutReason = LOCTEXT("Recovering", "Recovering from wounds."); return false;
	case EDispatchAgentStatus::Missing: OutReason = LOCTEXT("Missing", "Missing."); return false;
	case EDispatchAgentStatus::Dead: OutReason = LOCTEXT("Dead", "Dead."); return false;
	case EDispatchAgentStatus::NotRecruited: OutReason = LOCTEXT("NotRecruited", "Not in the crew."); return false;
	default: break;
	}
	if (Agent->Health01 < Settings->MinHealthToGo01)
	{
		OutReason = LOCTEXT("TooWounded", "Too badly hurt to go out.");
		return false;
	}
	if (Agent->Stress01 >= Settings->RefuseMissionStress01)
	{
		OutReason = LOCTEXT("TooStressed", "Refuses to go out: too scared.");
		return false;
	}
	OutReason = FText::GetEmpty();
	return true;
}

TArray<FName> UDispatchSubsystem::GetAvailableAgents() const
{
	TArray<FName> Result;
	FText Unused;
	for (const FDispatchAgentState& Agent : Crew)
	{
		if (CanAgentGo(Agent.AgentId, Unused))
		{
			Result.Add(Agent.AgentId);
		}
	}
	return Result;
}

float UDispatchSubsystem::GetEffectiveSkill10(FName AgentId, EDispatchMissionSkill Skill, bool bIncludeGear) const
{
	const FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent)
	{
		return 0.f;
	}
	const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous();
	float Value = Profile ? static_cast<float>(Profile->GetSkillRating10(Skill)) : 0.f;

	if (const float* XP = Agent->SkillXP.Find(Skill))
	{
		Value += FMath::FloorToFloat(*XP / FMath::Max(0.1f, GetDefault<UDispatchSettings>()->SkillXPPerPoint));
	}
	if (bIncludeGear)
	{
		const FDispatchGearStats Gear = GetAgentGearTotals(AgentId);
		if (const int32* Bonus = Gear.SkillBonus10.Find(Skill))
		{
			Value += static_cast<float>(*Bonus);
		}
	}
	return FMath::Clamp(Value, 0.f, 10.f);
}

void UDispatchSubsystem::HealAgent(FName AgentId, float Amount01)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Amount01 == 0.f)
	{
		return;
	}
	Agent->Health01 = FMath::Clamp(Agent->Health01 + Amount01, 0.f, 1.f);
	if (Agent->Status == EDispatchAgentStatus::Recovering && Agent->Health01 >= GetDefault<UDispatchSettings>()->RecoveryHealthThreshold01)
	{
		SetAgentStatus(*Agent, EDispatchAgentStatus::Available);
		return;
	}
	NotifyAgentChanged(AgentId);
}

void UDispatchSubsystem::AddAgentStress(FName AgentId, float Amount01)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Amount01 == 0.f)
	{
		return;
	}
	float Amount = Amount01;
	if (Amount > 0.f)
	{
		if (const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous())
		{
			Amount *= 1.f - FMath::Clamp(Profile->Composure01, 0.f, 0.9f);
		}
	}
	Agent->Stress01 = FMath::Clamp(Agent->Stress01 + Amount, 0.f, 1.f);
	NotifyAgentChanged(AgentId);
}

bool UDispatchSubsystem::ReturnMissingAgent(FName AgentId, float Health01)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || Agent->Status != EDispatchAgentStatus::Missing)
	{
		return false;
	}
	Agent->Health01 = FMath::Clamp(Health01, 0.05f, 1.f);
	Agent->CurrentMissionId.Invalidate();
	const FGameplayTag Zone = Agent->LastKnownZone;
	SetAgentStatus(*Agent, Agent->Health01 < GetDefault<UDispatchSettings>()->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available);

	FRandomStream Rng = MakeRng(GetTypeHash(AgentId));
	SayLine(FGuid(), NAME_None, GetRadioLines()->AgentFound, Rng, DispatchTags::Log_System, 0.f, AgentId);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Found, AgentId, Zone);
	return true;
}

bool UDispatchSubsystem::SetAgentInField(FName AgentId, bool bInField)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent)
	{
		return false;
	}
	if (bInField)
	{
		if (!Agent->IsInShip())
		{
			return Agent->Status == EDispatchAgentStatus::OnMission && !Agent->CurrentMissionId.IsValid();
		}
		Agent->CurrentMissionId.Invalidate();
		SetAgentStatus(*Agent, EDispatchAgentStatus::OnMission);
		return true;
	}
	if (Agent->Status != EDispatchAgentStatus::OnMission || Agent->CurrentMissionId.IsValid())
	{
		return false;
	}
	SetAgentStatus(*Agent, Agent->Health01 < GetDefault<UDispatchSettings>()->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available);
	return true;
}

TArray<FDispatchAgentState> UDispatchSubsystem::GetMissingAgents() const
{
	return Crew.FilterByPredicate([](const FDispatchAgentState& A) { return A.Status == EDispatchAgentStatus::Missing; });
}

void UDispatchSubsystem::RegisterAgentPawn(FName AgentId, APawn* Pawn)
{
	if (!AgentId.IsNone() && Pawn)
	{
		AgentPawns.Add(AgentId, Pawn);
	}
}

void UDispatchSubsystem::UnregisterAgentPawn(FName AgentId, APawn* Pawn)
{
	if (const TWeakObjectPtr<APawn>* Found = AgentPawns.Find(AgentId))
	{
		if (!Found->IsValid() || Found->Get() == Pawn)
		{
			AgentPawns.Remove(AgentId);
		}
	}
}

APawn* UDispatchSubsystem::GetAgentPawn(FName AgentId) const
{
	const TWeakObjectPtr<APawn>* Found = AgentPawns.Find(AgentId);
	return Found ? Found->Get() : nullptr;
}

FName UDispatchSubsystem::GetAgentIdOfPawn(const APawn* Pawn)
{
	const UDispatchAgentComponent* Agent = Pawn ? Pawn->FindComponentByClass<UDispatchAgentComponent>() : nullptr;
	return Agent ? Agent->GetAgentId() : NAME_None;
}

void UDispatchSubsystem::SetAgentStatus(FDispatchAgentState& Agent, EDispatchAgentStatus NewStatus)
{
	if (Agent.Status == NewStatus)
	{
		NotifyAgentChanged(Agent.AgentId);
		return;
	}
	Agent.Status = NewStatus;
	NotifyAgentChanged(Agent.AgentId);
}

void UDispatchSubsystem::NotifyAgentChanged(FName AgentId)
{
	OnAgentChanged.Broadcast(AgentId);
}

int32 UDispatchSubsystem::CountCrewInShipOrOut() const
{
	int32 Count = 0;
	for (const FDispatchAgentState& Agent : Crew)
	{
		if (Agent.IsInCrew())
		{
			++Count;
		}
	}
	return Count;
}

void UDispatchSubsystem::TickCrew(float DeltaSeconds)
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const float Days = DeltaSeconds / FMath::Max(60.f, Settings->SecondsPerDay);

	for (FDispatchAgentState& Agent : Crew)
	{
		if (!Agent.IsInShip())
		{
			continue;
		}
		const EDispatchAgentStatus OldStatus = Agent.Status;

		if (Agent.Health01 < 1.f)
		{
			float Rate = Settings->HealthRegenPerDay;
			float Healed = FMath::Min(1.f - Agent.Health01, Rate * Days);

			const FGameplayTag Medical = Settings->MedicalResource.IsValid() ? Settings->MedicalResource : DispatchTags::Resource_Medical;
			if (Agent.Status == EDispatchAgentStatus::Recovering && Settings->MedicalUnitsPerHealth > 0.f && GetStockpileAmount(Medical) > 0.f)
			{
				// Medical supplies speed recovery up; they are spent on the extra healing only.
				const float Boosted = FMath::Min(1.f - Agent.Health01, Rate * Settings->MedicalRegenMultiplier * Days);
				const float Extra = Boosted - Healed;
				const float Used = TakeFromStockpile(Medical, Extra * Settings->MedicalUnitsPerHealth);
				Healed += Used / Settings->MedicalUnitsPerHealth;
			}
			Agent.Health01 = FMath::Clamp(Agent.Health01 + Healed, 0.f, 1.f);
		}

		Agent.Stress01 = FMath::Max(0.f, Agent.Stress01 - Settings->StressDecayPerDay * Days);
		Agent.Fatigue01 = FMath::Max(0.f, Agent.Fatigue01 - Settings->FatigueDecayPerDay * Days);

		if (Agent.Status == EDispatchAgentStatus::Recovering && Agent.Health01 >= Settings->RecoveryHealthThreshold01)
		{
			Agent.Status = EDispatchAgentStatus::Available;
		}
		if (Agent.Status != OldStatus)
		{
			NotifyAgentChanged(Agent.AgentId);
		}
	}
}

void UDispatchSubsystem::GrantExperience(FDispatchAgentState& Agent, const UDispatchMissionDefinition* Definition, EDispatchMissionOutcome Outcome)
{
	if (!Definition)
	{
		return;
	}
	float Factor = 0.f;
	switch (Outcome)
	{
	case EDispatchMissionOutcome::Success: Factor = 1.f; break;
	case EDispatchMissionOutcome::Partial: Factor = 0.7f; break;
	case EDispatchMissionOutcome::Failure: Factor = 0.4f; break;
	default: break;
	}
	const float Total = Definition->experience * Factor;
	if (Total <= 0.f)
	{
		return;
	}

	TMap<EDispatchMissionSkill, float> Weights = Definition->successModel.skillWeights;
	if (Weights.Num() == 0)
	{
		Weights.Add(EDispatchMissionSkill::Combat, 1.f);
	}
	float Sum = 0.f;
	for (const TPair<EDispatchMissionSkill, float>& W : Weights)
	{
		Sum += FMath::Max(0.f, W.Value);
	}
	if (Sum <= DispatchPrivate::Epsilon)
	{
		return;
	}
	for (const TPair<EDispatchMissionSkill, float>& W : Weights)
	{
		Agent.SkillXP.FindOrAdd(W.Key) += Total * FMath::Max(0.f, W.Value) / Sum;
	}
}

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
		Total += Profile ? Profile->CarryCapacity : 4.f;
		Total += GetAgentGearTotals(Id).CarryBonus;
	}
	return Total;
}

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

float UDispatchSubsystem::GetDaysOfSupply(FGameplayTag Resource) const
{
	float PerDay = 0.f;
	const int32 Mouths = CountCrewInShipOrOut();
	for (const FDispatchUpkeepRule& Rule : GetUpkeepRules())
	{
		if (Rule.Resource.IsValid() && (Rule.Resource.MatchesTag(Resource) || Resource.MatchesTag(Rule.Resource)))
		{
			PerDay += Rule.PerAgentPerDay * Mouths;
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
		const float Needed = Rule.PerAgentPerDay * Mouths;
		const float Got = TakeFromStockpile(Rule.Resource, Needed);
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
				? FText::Format(LOCTEXT("NoZoneWith", "No known place still has {0} (or the team is already there)."), GetRadioLines()->GetResourceName(Definition->haulResource))
				: LOCTEXT("NoZone", "No place available for this mission right now.");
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

FGuid UDispatchSubsystem::RequestMissionForResource(FGameplayTag Resource, FText& OutReason)
{
	OutReason = FText::GetEmpty();
	if (!Resource.IsValid())
	{
		OutReason = LOCTEXT("NoResource", "Nothing asked.");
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
		OutReason = FText::Format(LOCTEXT("NoMissionFor", "No mission brings back {0}."), GetRadioLines()->GetResourceName(Resource));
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
		if (Offers.Num() < GetDefault<UDispatchSettings>()->MaxOpenOffers)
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
	AddTerm(LOCTEXT("TermBase", "Base"), OutBreakdown.baseChance01);

	int32 PenaltyValue10 = 0;
	switch (Model.difficultyPenaltyMetric)
	{
	case EDispatchMissionDifficultyMetric::MonsterChance: PenaltyValue10 = Difficulty.monsterChance10; break;
	case EDispatchMissionDifficultyMetric::LootChance: PenaltyValue10 = Difficulty.lootChance10; break;
	case EDispatchMissionDifficultyMetric::ComplicationChance: PenaltyValue10 = Difficulty.complicationChance10; break;
	default: break;
	}
	OutBreakdown.difficultyPenalty01 = FMath::Max(0.f, PenaltyValue10 * FMath::Max(0.f, Model.difficultyPenaltyPerPoint10));
	AddTerm(LOCTEXT("TermDifficulty", "Difficulty"), -OutBreakdown.difficultyPenalty01);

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

	AddTerm(LOCTEXT("TermSkills", "Skills"), OutBreakdown.skillBonus01);
	AddTerm(LOCTEXT("TermAffinity", "Knows the place"), OutBreakdown.affinityBonus01);
	AddTerm(LOCTEXT("TermGear", "Gear"), OutBreakdown.equipmentBonus01);

	float TeamBonus = 0.f;
	if (Counted > 1)
	{
		TeamBonus = (Counted - 1) * Settings->TeamSizeBonusPerExtraAgent;
		AddTerm(LOCTEXT("TermTeam", "Team size"), TeamBonus);
	}

	if (Counted > 0)
	{
		OutBreakdown.conditionPenalty01 = (StressSum / Counted) * Settings->StressPenaltyWeight
			+ (FatigueSum / Counted) * Settings->FatiguePenaltyWeight
			+ (WoundSum / Counted) * Settings->WoundPenaltyWeight;
		AddTerm(LOCTEXT("TermCondition", "Fear, fatigue, wounds"), -OutBreakdown.conditionPenalty01);
	}

	const float Danger = ZoneService ? ZoneService->GetZoneDanger(Target) : Target.Danger01;
	OutBreakdown.zoneDangerPenalty01 = FMath::Clamp(Danger, 0.f, 1.f) * Settings->ZoneDangerPenaltyWeight;
	AddTerm(LOCTEXT("TermDanger", "Zone danger"), -OutBreakdown.zoneDangerPenalty01);

	const float Raw = OutBreakdown.baseChance01 + OutBreakdown.skillBonus01 + OutBreakdown.affinityBonus01 + OutBreakdown.equipmentBonus01 + TeamBonus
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

// =============================================================================================
// Missions: accept

bool UDispatchSubsystem::CanAcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds, FText& OutReason) const
{
	FDispatchMissionOffer Offer;
	if (!TryGetOffer(OfferId, Offer) || !Offer.definition)
	{
		OutReason = LOCTEXT("OfferGone", "This mission is no longer offered.");
		return false;
	}

	const FDispatchMissionSuccessModel& Model = Offer.definition->successModel;
	const int32 MinAgents = Offer.missionMode == EDispatchMissionMode::FPS ? 1 : FMath::Max(1, Model.minAgents);
	const int32 MaxAgents = Offer.missionMode == EDispatchMissionMode::FPS ? 1 : FMath::Max(MinAgents, Model.maxAgents);
	if (AgentIds.Num() < MinAgents || AgentIds.Num() > MaxAgents)
	{
		OutReason = FText::Format(LOCTEXT("TeamSize", "Needs {0} to {1} crew members."), FText::AsNumber(MinAgents), FText::AsNumber(MaxAgents));
		return false;
	}

	TSet<FName> Seen;
	for (const FName& Id : AgentIds)
	{
		if (Seen.Contains(Id))
		{
			OutReason = LOCTEXT("Duplicate", "The same crew member is picked twice.");
			return false;
		}
		Seen.Add(Id);

		FText AgentReason;
		if (!CanAgentGo(Id, AgentReason))
		{
			OutReason = FText::Format(LOCTEXT("AgentCannot", "{0}: {1}"), GetAgentDisplayName(Id), AgentReason);
			return false;
		}
	}
	OutReason = FText::GetEmpty();
	return true;
}

FGuid UDispatchSubsystem::AcceptOffer(const FGuid& OfferId, const TArray<FName>& AgentIds)
{
	FText Reason;
	if (!CanAcceptOffer(OfferId, AgentIds, Reason))
	{
		UE_LOG(LogDispatch, Warning, TEXT("[Dispatch] Offer %s refused: %s"), *OfferId.ToString(), *Reason.ToString());
		// Saying no on the radio is part of the fiction.
		for (const FName& Id : AgentIds)
		{
			const FDispatchAgentState* Agent = FindAgent(Id);
			if (Agent && Agent->Status == EDispatchAgentStatus::Available && Agent->Stress01 >= GetDefault<UDispatchSettings>()->RefuseMissionStress01)
			{
				FRandomStream Rng = MakeRng(GetTypeHash(Id));
				SayLine(FGuid(), Id, GetRadioLines()->Refusal, Rng, DispatchTags::Log_Radio);
				break;
			}
		}
		return FGuid();
	}

	FDispatchMissionOffer Offer;
	TryGetOffer(OfferId, Offer);
	Offers.RemoveAll([&](const FDispatchMissionOffer& O) { return O.offerId == OfferId; });

	FDispatchActiveMission Mission;
	Mission.missionId = FGuid::NewGuid();
	Mission.sourceOfferId = Offer.offerId;
	Mission.definition = Offer.definition;
	Mission.missionMode = Offer.missionMode;
	Mission.missionLocation = Offer.missionLocation;
	Mission.locationActor = Offer.locationActor;
	Mission.worldLocation = Offer.worldLocation;
	Mission.difficulty = Offer.difficulty;
	Mission.seed = Offer.seed;
	Mission.target = Offer.target;
	Mission.agentIds = AgentIds;
	Mission.activeAgentIds = AgentIds;
	Mission.startTime = ElapsedSeconds;

	FDispatchMissionSuccessBreakdown Breakdown;
	Mission.successChance01 = ComputeSuccessChance(Offer.definition, Offer.difficulty, Offer.target, AgentIds, Breakdown);

	const UDispatchMissionDefinition* Def = Offer.definition;
	for (const FName& Id : AgentIds)
	{
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		Agent->CurrentMissionId = Mission.missionId;
		Agent->Status = EDispatchAgentStatus::OnMission;
		Agent->Fatigue01 = FMath::Clamp(Agent->Fatigue01 + Def->fatiguePerMission01, 0.f, 1.f);
		if (const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous())
		{
			Mission.assignedProfiles.AddUnique(const_cast<UDispatchAgentProfile*>(Profile));
		}
		if (APawn* Pawn = GetAgentPawn(Id))
		{
			Mission.assignedAgents.Add(Pawn);
		}
	}

	const FGuid MissionId = Mission.missionId;
	Missions.Add(MoveTemp(Mission));

	// Going out is stressful in itself and wears the gear.
	FRandomStream Rng = MakeRng(GetTypeHash(MissionId));
	for (const FName& Id : AgentIds)
	{
		AddAgentStress(Id, Def->stressPerMission01);
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		for (FDispatchLoadoutEntry& Entry : Agent->Loadout)
		{
			FDispatchGearStats Stats;
			if (Entry.IsUsable() && GetGearStats(Entry.Item, Stats))
			{
				// Never broken by just leaving: a piece at its last use still goes out once more.
				Entry.Condition01 = FMath::Max(0.01f, Entry.Condition01 - Stats.WearPerMission01);
			}
		}
		NotifyAgentChanged(Id);
	}

	OnOfferAccepted.Broadcast(OfferId, MissionId);
	OnOfferRemoved.Broadcast(OfferId);

	if (FDispatchActiveMission* Added = FindMissionMutable(MissionId))
	{
		SetMissionState(*Added, EDispatchMissionState::Accepted);
	}
	SayLine(MissionId, AgentIds.Num() > 0 ? AgentIds[0] : NAME_None, GetRadioLines()->Departure, Rng, DispatchTags::Log_Radio);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Mission_Accepted, AgentIds.Num() > 0 ? AgentIds[0] : NAME_None, Offer.target.Zone, Offer.target.Resource);

	if (FDispatchActiveMission* Added = FindMissionMutable(MissionId))
	{
		SetMissionState(*Added, EDispatchMissionState::Traveling);
	}
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s accepted: %d agent(s) to %s, chance %.0f%%"),
		*MissionId.ToString(), AgentIds.Num(), *Offer.target.Zone.ToString(), Breakdown.finalChance01 * 100.f);
	return MissionId;
}

FDispatchActiveMission* UDispatchSubsystem::FindMissionMutable(const FGuid& MissionId)
{
	return MissionId.IsValid() ? Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.missionId == MissionId; }) : nullptr;
}

bool UDispatchSubsystem::TryGetActiveMission(const FGuid& MissionId, FDispatchActiveMission& OutMission) const
{
	if (const FDispatchActiveMission* Found = Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.missionId == MissionId; }))
	{
		OutMission = *Found;
		return true;
	}
	return false;
}

bool UDispatchSubsystem::TryGetActiveMissionFromOffer(const FGuid& SourceOfferId, FDispatchActiveMission& OutMission) const
{
	if (const FDispatchActiveMission* Found = Missions.FindByPredicate([&](const FDispatchActiveMission& M) { return M.sourceOfferId == SourceOfferId; }))
	{
		OutMission = *Found;
		return true;
	}
	return false;
}

bool UDispatchSubsystem::IsAgentBusy(FName AgentId) const
{
	const FDispatchAgentState* Agent = FindAgent(AgentId);
	return Agent && Agent->Status == EDispatchAgentStatus::OnMission;
}

// =============================================================================================
// Missions: simulation

EDispatchStageFlags UDispatchSubsystem::StageOf(EDispatchMissionState State) const
{
	switch (State)
	{
	case EDispatchMissionState::Accepted:
	case EDispatchMissionState::Traveling: return EDispatchStageFlags::Travel;
	case EDispatchMissionState::Working: return EDispatchStageFlags::Work;
	case EDispatchMissionState::Returning: return EDispatchStageFlags::Return;
	default: return EDispatchStageFlags::None;
	}
}

float UDispatchSubsystem::RollStageDuration(const FDispatchActiveMission& Mission, EDispatchMissionState State) const
{
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const UDispatchMissionDefinition* Def = Mission.definition;
	FRandomStream Rng(HashCombine(GetTypeHash(Mission.seed), GetTypeHash(static_cast<int32>(State) * 97 + Mission.firedEventIds.Num())));

	FVector2D Range(1.f, 1.f);
	const bool bTravel = State == EDispatchMissionState::Traveling || State == EDispatchMissionState::Returning;
	if (Def)
	{
		if (bTravel && Def->bScaleTravelWithZoneDistance && Mission.target.TravelCost > 0.f)
		{
			const float Base = Mission.target.TravelCost * Settings->SecondsPerTravelCostUnit;
			Range = FVector2D(Base * (1.f - Settings->TravelTimeJitter01), Base * (1.f + Settings->TravelTimeJitter01));
		}
		else if (State == EDispatchMissionState::Traveling)
		{
			Range = Def->travelDurationRangeSec;
		}
		else if (State == EDispatchMissionState::Working)
		{
			Range = Def->workDurationRangeSec;
		}
		else if (State == EDispatchMissionState::Returning)
		{
			Range = Def->returnDurationRangeSec;
		}
	}
	if (State == EDispatchMissionState::Accepted)
	{
		return 0.f;
	}

	float Duration = DispatchPrivate::RandIn(Rng, Range.X, Range.Y);
	if (State == EDispatchMissionState::Returning)
	{
		// Carrying the wounded slows everyone down.
		float WorstHealth = 1.f;
		for (const FName& Id : Mission.activeAgentIds)
		{
			if (const FDispatchAgentState* Agent = FindAgent(Id))
			{
				WorstHealth = FMath::Min(WorstHealth, Agent->Health01);
			}
		}
		Duration *= 1.f + Settings->WoundedReturnSlowdown01 * (1.f - WorstHealth);
	}
	return FMath::Max(0.1f, Duration);
}

FName UDispatchSubsystem::EventIdOf(const UDispatchMissionEvent* Event, int32 Index) const
{
	if (Event && !Event->EventId.IsNone())
	{
		return Event->EventId;
	}
	return FName(*FString::Printf(TEXT("Event%d"), Index));
}

void UDispatchSubsystem::RollStageEvents(FDispatchActiveMission& Mission, EDispatchStageFlags Stage)
{
	const UDispatchMissionDefinition* Def = Mission.definition;
	if (!Def || Stage == EDispatchStageFlags::None)
	{
		return;
	}

	FDispatchEventChanceInputs Inputs;
	Inputs.Mission = &Mission;
	Inputs.ZoneDanger01 = ZoneService ? ZoneService->GetZoneDanger(Mission.target) : Mission.target.Danger01;
	Inputs.TeamCombatPower01 = GetTeamCombatPower(Mission.activeAgentIds);
	Inputs.TeamTraits = GetTeamTraits(Mission.activeAgentIds);
	const TArray<FName> Team = Mission.activeAgentIds;
	Inputs.BestTeamSkill10 = [this, Team](EDispatchMissionSkill Skill) { return GetBestTeamSkill(Team, Skill); };

	FRandomStream Rng(HashCombine(GetTypeHash(Mission.seed), GetTypeHash(static_cast<int32>(Stage) * 7919 + Mission.firedEventIds.Num() * 31)));

	for (int32 i = 0; i < Def->events.Num(); ++i)
	{
		const UDispatchMissionEvent* Event = Def->events[i];
		if (!Event || !Event->HappensInStage(Stage))
		{
			continue;
		}
		if (Event->bOncePerMission && Mission.firedEventIds.Contains(EventIdOf(Event, i)))
		{
			continue;
		}
		if (!Event->CanHappen(Inputs))
		{
			continue;
		}
		const float Chance = Event->ComputeChance(Inputs);
		if (Rng.FRand() < Chance)
		{
			FDispatchPendingEvent& Pending = Mission.pendingEvents.AddDefaulted_GetRef();
			Pending.EventIndex = i;
			Pending.TriggerAtStageTime = Rng.FRandRange(0.15f, 0.85f) * Mission.stageDuration;
		}
	}
	Mission.pendingEvents.Sort([](const FDispatchPendingEvent& A, const FDispatchPendingEvent& B)
	{
		return A.TriggerAtStageTime < B.TriggerAtStageTime;
	});
}

void UDispatchSubsystem::SetMissionState(FDispatchActiveMission& Mission, EDispatchMissionState NewState)
{
	Mission.state = NewState;
	Mission.stageTime = 0.f;
	Mission.stageProgress01 = 0.f;
	Mission.stageDuration = RollStageDuration(Mission, NewState);
	Mission.pendingEvents.Reset();
	RollStageEvents(Mission, StageOf(NewState));

	// Copy: listeners may add missions and reallocate the array.
	const FGuid Id = Mission.missionId;
	OnMissionStateChanged.Broadcast(Id, NewState);
}

void UDispatchSubsystem::TickMissions(float DeltaSeconds)
{
	// Index loop: missions can be added while we iterate (they are simply ticked next frame or now).
	for (int32 i = 0; i < Missions.Num(); ++i)
	{
		if (Missions[i].IsFinished())
		{
			continue;
		}
		const FGuid Id = Missions[i].missionId;

		float Progress = 0.f;
		TArray<int32> DueEvents;
		EDispatchStageFlags Stage = EDispatchStageFlags::None;
		{
			FDispatchActiveMission& M = Missions[i];
			M.stageTime += DeltaSeconds;
			M.stageProgress01 = M.stageDuration > 0.f ? FMath::Clamp(M.stageTime / M.stageDuration, 0.f, 1.f) : 1.f;
			Progress = M.stageProgress01;
			Stage = StageOf(M.state);
			while (M.pendingEvents.Num() > 0 && M.pendingEvents[0].TriggerAtStageTime <= M.stageTime)
			{
				DueEvents.Add(M.pendingEvents[0].EventIndex);
				M.pendingEvents.RemoveAt(0);
			}
		}
		OnMissionProgress.Broadcast(Id, Progress);

		for (const int32 EventIndex : DueEvents)
		{
			FireEvent(Id, EventIndex, Stage);
		}

		FDispatchActiveMission* M = FindMissionMutable(Id);
		if (!M || M->IsFinished() || M->stageTime < M->stageDuration)
		{
			continue;
		}

		switch (M->state)
		{
		case EDispatchMissionState::Accepted:
		case EDispatchMissionState::Traveling:
		{
			SetMissionState(*M, EDispatchMissionState::Working);
			FRandomStream Rng = MakeRng(GetTypeHash(Id) + 1);
			if (const FDispatchActiveMission* Now = FindMissionMutable(Id))
			{
				SayLine(Id, Now->activeAgentIds.Num() > 0 ? Now->activeAgentIds[0] : NAME_None, GetRadioLines()->Arrival, Rng, DispatchTags::Log_Radio);
			}
			break;
		}
		case EDispatchMissionState::Working:
			ResolveWork(*M);
			if (FDispatchActiveMission* Now = FindMissionMutable(Id))
			{
				if (!Now->IsFinished())
				{
					SetMissionState(*Now, EDispatchMissionState::Returning);
				}
			}
			break;
		case EDispatchMissionState::Returning:
			FinishMission(Id);
			break;
		default:
			break;
		}
	}

	CleanupFinishedMissions();
}

void UDispatchSubsystem::CleanupFinishedMissions()
{
	Missions.RemoveAll([this](const FDispatchActiveMission& M)
	{
		return M.IsFinished() && M.finishedTime >= 0.0 && ElapsedSeconds - M.finishedTime > DispatchPrivate::FinishedMissionLingerSec;
	});
}

void UDispatchSubsystem::FireEvent(const FGuid& MissionId, int32 EventIndex, EDispatchStageFlags Stage)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || !M->definition || !M->definition->events.IsValidIndex(EventIndex))
	{
		return;
	}
	const UDispatchMissionEvent* Event = M->definition->events[EventIndex];
	if (!Event)
	{
		return;
	}
	const FName EventId = EventIdOf(Event, EventIndex);
	if (Event->bOncePerMission && M->firedEventIds.Contains(EventId))
	{
		return;
	}
	M->firedEventIds.Add(EventId);

	FRandomStream Rng(HashCombine(GetTypeHash(M->seed), GetTypeHash(EventId)) + M->firedEventIds.Num());

	// Who is hit.
	TArray<FName> Targets;
	const TArray<FName> Team = M->activeAgentIds;
	if (Team.Num() == 0)
	{
		return;
	}
	switch (Event->Target)
	{
	case EDispatchEventTarget::WholeTeam:
		Targets = Team;
		break;
	case EDispatchEventTarget::WeakestAgent:
	{
		FName Weakest = Team[0];
		float Lowest = 2.f;
		for (const FName& Id : Team)
		{
			const FDispatchAgentState* Agent = FindAgent(Id);
			if (Agent && Agent->Health01 < Lowest)
			{
				Lowest = Agent->Health01;
				Weakest = Id;
			}
		}
		Targets.Add(Weakest);
		break;
	}
	case EDispatchEventTarget::MostSkilledAgent:
	{
		FName Best = Team[0];
		float Highest = -1.f;
		for (const FName& Id : Team)
		{
			const float Skill = GetEffectiveSkill10(Id, Event->MitigatingSkill);
			if (Skill > Highest)
			{
				Highest = Skill;
				Best = Id;
			}
		}
		Targets.Add(Best);
		break;
	}
	case EDispatchEventTarget::RandomAgent:
	default:
		Targets.Add(Team[Rng.RandRange(0, Team.Num() - 1)]);
		break;
	}

	const FGameplayTag Kind = Event->LogKind.IsValid() ? Event->LogKind : DispatchTags::Log_Radio;
	SayLine(MissionId, Targets[0], Event->RadioLines, Rng, Kind);

	bApplyingEffects = true;
	if (Event->bIsCombatEncounter)
	{
		for (const FName& Id : Team)
		{
			WearAgentGear(Id, -1.f, /*bWeaponsOnly*/ true, Rng);
		}
	}

	FDispatchEffectContext Context;
	Context.Dispatch = this;
	Context.MissionId = MissionId;
	Context.TargetAgents = Targets;
	Context.Rng = &Rng;
	Context.Stage = Stage;
	Context.EventId = EventId;
	for (const UDispatchMissionEffect* Effect : Event->Effects)
	{
		if (Effect)
		{
			Effect->Apply(Context);
		}
	}
	bApplyingEffects = false;

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s: event %s"), *MissionId.ToString(), *EventId.ToString());
	CheckWipeout(MissionId);
}

void UDispatchSubsystem::ResolveWork(FDispatchActiveMission& InMission)
{
	const FGuid Id = InMission.missionId;
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();
	const UDispatchMissionDefinition* Def = InMission.definition;
	if (!Def)
	{
		InMission.outcome = EDispatchMissionOutcome::Failure;
		return;
	}
	if (InMission.outcome != EDispatchMissionOutcome::None)
	{
		// Already decided (the team turned back).
		return;
	}

	FDispatchMissionSuccessBreakdown Breakdown;
	const FDispatchMissionSuccessModel& Model = Def->successModel;
	float Chance = ComputeSuccessChance(Def, InMission.difficulty, InMission.target, InMission.activeAgentIds, Breakdown) + InMission.successModifier01;
	Chance = FMath::Clamp(Chance, FMath::Min(Model.clampMin01, Model.clampMax01), FMath::Max(Model.clampMin01, Model.clampMax01));
	InMission.successChance01 = Chance;

	FRandomStream Rng(HashCombine(GetTypeHash(InMission.seed), 424242u));
	const float Roll = Rng.FRand();
	EDispatchMissionOutcome Outcome = EDispatchMissionOutcome::Failure;
	if (Roll < Chance)
	{
		Outcome = EDispatchMissionOutcome::Success;
	}
	else if (Roll < Chance + Settings->PartialSuccessBand01)
	{
		Outcome = EDispatchMissionOutcome::Partial;
	}
	InMission.outcome = Outcome;

	const float Multiplier = DispatchPrivate::OutcomeHaulMultiplier(Outcome, Settings);
	const FDispatchMissionTarget Target = InMission.target;
	const TArray<FName> Team = InMission.activeAgentIds;
	const FDispatchMissionDifficulty Difficulty = InMission.difficulty;
	// From here on, InMission may be invalidated by listeners: use Id.

	bool bZoneAlmostEmpty = false;
	float Collected = 0.f;
	if (Multiplier > 0.f && Target.Resource.IsValid())
	{
		const float Wanted = GetTeamCarryCapacity(Team) * Def->haulMultiplier * Multiplier;
		Collected = ZoneService ? ZoneService->CollectResource(Target, Target.Resource, Wanted) : Wanted;
		if (Collected > 0.f)
		{
			FDispatchHaulEntry Haul;
			Haul.Resource = Target.Resource;
			Haul.Amount = Collected;
			AddHaul(Id, Haul);
		}
		bZoneAlmostEmpty = Collected < Wanted * 0.5f;
	}

	if (Multiplier > 0.f)
	{
		for (const FDispatchRewardEntry& Reward : Def->rewards)
		{
			if (Outcome == EDispatchMissionOutcome::Partial && !Reward.bGrantedOnPartial)
			{
				continue;
			}
			if (Rng.FRand() <= Reward.Chance01)
			{
				GrantReward(Id, Reward, Outcome == EDispatchMissionOutcome::Partial ? 0.5f : 1.f, Rng);
			}
		}

		if (ZoneService && Def->bonusFindAmount > 0.f && Rng.FRand() < Difficulty.lootChance10 / 10.f)
		{
			FDispatchHaulEntry Bonus;
			if (ZoneService->CollectBonusFind(Target, Rng.RandHelper(MAX_int32), Def->bonusFindAmount, Bonus))
			{
				AddHaul(Id, Bonus);
			}
		}
	}

	const FName Speaker = Team.Num() > 0 ? Team[0] : NAME_None;
	if (bZoneAlmostEmpty)
	{
		SayLine(Id, Speaker, GetRadioLines()->ZoneEmpty, Rng, DispatchTags::Log_Radio, Collected);
	}
	const UDispatchRadioLines* Lines = GetRadioLines();
	const TArray<FDispatchRadioLine>& OutcomeLines = Outcome == EDispatchMissionOutcome::Success ? Lines->WorkSuccess
		: (Outcome == EDispatchMissionOutcome::Partial ? Lines->WorkPartial : Lines->WorkFailure);
	SayLine(Id, Speaker, OutcomeLines, Rng, DispatchTags::Log_Radio, Collected);

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s work done: chance %.0f%%, roll %.2f -> %s, %.1f %s"),
		*Id.ToString(), Chance * 100.f, Roll, *UEnum::GetValueAsString(Outcome), Collected, *Target.Resource.ToString());
}

void UDispatchSubsystem::CheckWipeout(const FGuid& MissionId)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->activeAgentIds.Num() > 0)
	{
		return;
	}
	M->outcome = EDispatchMissionOutcome::Wipeout;
	FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 7);
	SayLine(MissionId, NAME_None, GetRadioLines()->SignalLost, Rng, DispatchTags::Log_Alert);
	FinishMission(MissionId);
}

void UDispatchSubsystem::FinishMission(const FGuid& MissionId)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished())
	{
		return;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	if (M->activeAgentIds.Num() == 0)
	{
		M->outcome = EDispatchMissionOutcome::Wipeout;
	}
	else if (M->outcome == EDispatchMissionOutcome::None)
	{
		M->outcome = EDispatchMissionOutcome::Failure;
	}
	const EDispatchMissionOutcome Outcome = M->outcome;
	const bool bSuccess = Outcome == EDispatchMissionOutcome::Success || Outcome == EDispatchMissionOutcome::Partial;

	// Report (copy everything we need before any broadcast).
	FDispatchMissionReport Report;
	Report.MissionId = MissionId;
	Report.Definition = M->definition.Get();
	Report.Target = M->target;
	Report.Outcome = Outcome;
	Report.AgentIds = M->agentIds;
	Report.Haul = Outcome == EDispatchMissionOutcome::Wipeout ? TArray<FDispatchHaulEntry>() : M->haul;
	Report.FinishedTime = ElapsedSeconds;
	const TArray<FName> Returning = M->activeAgentIds;
	const UDispatchMissionDefinition* Def = M->definition;
	const FGameplayTag Zone = M->target.Zone;
	M->finishedTime = ElapsedSeconds;

	for (const FName& Id : M->agentIds)
	{
		FDispatchCasualty Casualty;
		if (const FDispatchCasualty* Known = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == Id; }))
		{
			Casualty = *Known;
		}
		Casualty.AgentId = Id;
		if (const FDispatchAgentState* Agent = FindAgent(Id))
		{
			Casualty.Status = Returning.Contains(Id)
				? (Agent->Health01 < Settings->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available)
				: Agent->Status;
		}
		Report.Casualties.Add(Casualty);
	}

	if (bSuccess && Def && !Def->bRepeatable)
	{
		CompletedOnce.AddUnique(TSoftObjectPtr<UDispatchMissionDefinition>(const_cast<UDispatchMissionDefinition*>(Def)));
	}

	// The team is back: haul to the stores, agents home.
	for (const FDispatchHaulEntry& Haul : Report.Haul)
	{
		if (Haul.IsResource())
		{
			AddToStockpile(Haul.Resource, Haul.Amount);
		}
		if (Haul.IsItem())
		{
			AddItemToStockpile(Haul.Item, Haul.Count, Haul.Condition01);
		}
	}

	for (const FName& Id : Returning)
	{
		FDispatchAgentState* Agent = FindAgent(Id);
		if (!Agent)
		{
			continue;
		}
		Agent->CurrentMissionId.Invalidate();
		Agent->Status = Agent->Health01 < Settings->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available;
		if (bSuccess)
		{
			++Agent->MissionsSucceeded;
		}
		else
		{
			++Agent->MissionsFailed;
		}
		GrantExperience(*Agent, Def, Outcome);
	}

	Reports.Add(Report);
	while (Reports.Num() > Settings->MaxReports)
	{
		Reports.RemoveAt(0);
	}

	FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 3);
	if (Returning.Num() > 0)
	{
		const TArray<FDispatchRadioLine>& Lines = GetRadioLines()->BackInShip;
		float Hauled = 0.f;
		for (const FDispatchHaulEntry& Haul : Report.Haul)
		{
			Hauled += Haul.Amount;
		}
		SayLine(MissionId, Returning[0], Lines, Rng, DispatchTags::Log_Report, Hauled);
	}

	if (FDispatchActiveMission* Now = FindMissionMutable(MissionId))
	{
		SetMissionState(*Now, bSuccess ? EDispatchMissionState::Completed : EDispatchMissionState::Failed);
	}
	for (const FName& Id : Returning)
	{
		NotifyAgentChanged(Id);
		PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Returned, Id, Zone);
	}
	OnMissionFinished.Broadcast(Report);
	PublishGameplayEvent(bSuccess ? DispatchTags::Event_Dispatch_Mission_Completed : DispatchTags::Event_Dispatch_Mission_Failed,
		Returning.Num() > 0 ? Returning[0] : NAME_None, Zone, Report.Target.Resource);
	CheckLowSupplies();

	UE_LOG(LogDispatch, Log, TEXT("[Dispatch] Mission %s finished: %s, %d/%d back."),
		*MissionId.ToString(), *UEnum::GetValueAsString(Outcome), Returning.Num(), Report.AgentIds.Num());
}

bool UDispatchSubsystem::RecallMission(const FGuid& MissionId)
{
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->state == EDispatchMissionState::Returning)
	{
		return false;
	}
	TurnBack(MissionId, /*bByRecall*/ true);
	return true;
}

// =============================================================================================
// Missions: what effects do

void UDispatchSubsystem::DamageAgent(FName AgentId, float Damage01, const FGuid& MissionId, FGameplayTag Condition, bool bCanTakeDown)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Damage01 <= 0.f)
	{
		return;
	}
	const UDispatchAgentProfile* Profile = Agent->Profile.LoadSynchronous();
	const float Reduction = FMath::Clamp((Profile ? Profile->Toughness01 : 0.f) + GetAgentGearTotals(AgentId).Protection01, 0.f, 0.9f);
	const float Damage = Damage01 * (1.f - Reduction);

	Agent = FindAgent(AgentId);
	const float Before = Agent->Health01;
	Agent->Health01 = FMath::Max(bCanTakeDown ? 0.f : 0.05f, Before - Damage);
	if (Condition.IsValid())
	{
		Agent->Conditions.AddTag(Condition);
	}
	const float Lost = Before - Agent->Health01;
	const bool bDown = Agent->Health01 <= DispatchPrivate::Epsilon;

	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		FDispatchCasualty* Casualty = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == AgentId; });
		if (!Casualty)
		{
			Casualty = &M->casualties.AddDefaulted_GetRef();
			Casualty->AgentId = AgentId;
			Casualty->Status = EDispatchAgentStatus::OnMission;
		}
		Casualty->HealthLost01 += Lost;
	}

	// Pain is frightening.
	AddAgentStress(AgentId, Damage * 0.5f);

	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	FRandomStream Rng = MakeRng(GetTypeHash(AgentId) + FMath::RoundToInt(Damage * 1000.f));
	SayLine(MissionId, AgentId, GetRadioLines()->AgentInjured, Rng, DispatchTags::Log_Alert);
	PublishGameplayEvent(DispatchTags::Event_Dispatch_Agent_Injured, AgentId, M ? M->target.Zone : FGameplayTag());

	if (bDown && bCanTakeDown)
	{
		const bool bDead = Rng.FRand() >= GetDefault<UDispatchSettings>()->MissingInsteadOfDeathChance01;
		LoseAgent(AgentId, MissionId, bDead);
	}
	else
	{
		NotifyAgentChanged(AgentId);
	}
}

void UDispatchSubsystem::LoseAgent(FName AgentId, const FGuid& MissionId, bool bDead)
{
	FDispatchAgentState* Agent = FindAgent(AgentId);
	if (!Agent || !Agent->IsAlive() || Agent->Status == EDispatchAgentStatus::Missing)
	{
		return;
	}
	const UDispatchSettings* Settings = GetDefault<UDispatchSettings>();

	FGameplayTag Zone;
	TArray<FName> Others;
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->activeAgentIds.Remove(AgentId);
		Others = M->activeAgentIds;
		Zone = M->target.Zone;
		FDispatchCasualty* Casualty = M->casualties.FindByPredicate([&](const FDispatchCasualty& C) { return C.AgentId == AgentId; });
		if (!Casualty)
		{
			Casualty = &M->casualties.AddDefaulted_GetRef();
			Casualty->AgentId = AgentId;
		}
		Casualty->Status = bDead ? EDispatchAgentStatus::Dead : EDispatchAgentStatus::Missing;
	}

	Agent = FindAgent(AgentId);
	const EDispatchAgentStatus NewStatus = bDead ? EDispatchAgentStatus::Dead : EDispatchAgentStatus::Missing;
	Agent->LastKnownZone = Zone;
	Agent->CurrentMissionId.Invalidate();
	if (bDead)
	{
		Agent->Health01 = 0.f;
		Agent->Loadout.Reset();
	}
	else
	{
		// Missing: alive somewhere, keeps what he carries (found again with it).
		Agent->Health01 = FMath::Max(Agent->Health01, 0.1f);
	}
	SetAgentStatus(*Agent, NewStatus);

	// Everyone feels it.
	TArray<FName> CrewIds;
	for (const FDispatchAgentState& Other : Crew)
	{
		if (Other.IsInCrew())
		{
			CrewIds.Add(Other.AgentId);
		}
	}
	for (const FName& Id : CrewIds)
	{
		AddAgentStress(Id, Settings->StressOnCrewLoss01);
	}

	FRandomStream Rng = MakeRng(GetTypeHash(AgentId) * 3);
	SayLine(MissionId, Others.Num() > 0 ? Others[0] : NAME_None, GetRadioLines()->AgentLost, Rng, DispatchTags::Log_Alert, 0.f, AgentId);

	if (ZoneService)
	{
		ZoneService->OnAgentLost(AgentId, Zone, NewStatus);
	}
	PublishGameplayEvent(bDead ? DispatchTags::Event_Dispatch_Agent_Dead : DispatchTags::Event_Dispatch_Agent_Missing, AgentId, Zone);

	if (!bApplyingEffects)
	{
		CheckWipeout(MissionId);
	}
}

void UDispatchSubsystem::DelayMission(const FGuid& MissionId, float Seconds)
{
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->stageDuration = FMath::Max(0.1f, M->stageDuration + Seconds);
	}
}

void UDispatchSubsystem::AddMissionSuccessModifier(const FGuid& MissionId, float Delta01)
{
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->successModifier01 += Delta01;
	}
}

void UDispatchSubsystem::GrantReward(const FGuid& MissionId, const FDispatchRewardEntry& Reward, float Multiplier, FRandomStream& Rng)
{
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || Multiplier <= 0.f)
	{
		return;
	}
	const FDispatchMissionTarget Target = M->target;

	if (Reward.Resource.IsValid())
	{
		float Amount = DispatchPrivate::RandIn(Rng, Reward.AmountRange.X, Reward.AmountRange.Y) * Multiplier;
		if (Reward.bTakeFromTargetZone && ZoneService)
		{
			Amount = ZoneService->CollectResource(Target, Reward.Resource, Amount);
		}
		if (Amount > 0.f)
		{
			FDispatchHaulEntry Haul;
			Haul.Resource = Reward.Resource;
			Haul.Amount = Amount;
			AddHaul(MissionId, Haul);
		}
	}
	if (!Reward.Item.IsNull())
	{
		const int32 Count = FMath::RoundToInt(Rng.RandRange(FMath::Min(Reward.CountRange.X, Reward.CountRange.Y), FMath::Max(Reward.CountRange.X, Reward.CountRange.Y)) * Multiplier);
		if (Count > 0)
		{
			FDispatchHaulEntry Haul;
			Haul.Item = Reward.Item;
			Haul.Count = Count;
			AddHaul(MissionId, Haul);
		}
	}
}

void UDispatchSubsystem::AddHaul(const FGuid& MissionId, const FDispatchHaulEntry& Entry)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || (!Entry.IsResource() && !Entry.IsItem()))
	{
		return;
	}
	if (Entry.IsResource())
	{
		if (FDispatchHaulEntry* Same = M->haul.FindByPredicate([&](const FDispatchHaulEntry& H) { return H.Resource == Entry.Resource && H.Item.IsNull(); }))
		{
			Same->Amount += Entry.Amount;
			return;
		}
	}
	else if (FDispatchHaulEntry* Same = M->haul.FindByPredicate([&](const FDispatchHaulEntry& H) { return H.Item == Entry.Item && FMath::IsNearlyEqual(H.Condition01, Entry.Condition01, 0.01f); }))
	{
		Same->Count += Entry.Count;
		return;
	}
	M->haul.Add(Entry);
}

void UDispatchSubsystem::TurnBack(const FGuid& MissionId, bool bByRecall)
{
	FDispatchActiveMission* M = FindMissionMutable(MissionId);
	if (!M || M->IsFinished() || M->state == EDispatchMissionState::Returning)
	{
		return;
	}
	const bool bWasTraveling = M->state == EDispatchMissionState::Traveling || M->state == EDispatchMissionState::Accepted;
	const float Walked = M->stageTime;
	if (M->outcome == EDispatchMissionOutcome::None)
	{
		// Turned back before the work was done.
		M->outcome = EDispatchMissionOutcome::Failure;
	}
	M->bRecalled = bByRecall;
	const FName Speaker = M->activeAgentIds.Num() > 0 ? M->activeAgentIds[0] : NAME_None;

	SetMissionState(*M, EDispatchMissionState::Returning);
	if (bWasTraveling)
	{
		if (FDispatchActiveMission* Now = FindMissionMutable(MissionId))
		{
			// Half way there = half way back.
			Now->stageDuration = FMath::Max(3.f, Walked);
		}
	}
	if (bByRecall)
	{
		FRandomStream Rng = MakeRng(GetTypeHash(MissionId) + 11);
		SayLine(MissionId, Speaker, GetRadioLines()->Recalled, Rng, DispatchTags::Log_Radio);
	}
}

// =============================================================================================
// Log and radio

FText UDispatchSubsystem::ShortTagName(const FGameplayTag& Tag)
{
	FString Name = Tag.ToString();
	int32 Dot = INDEX_NONE;
	if (Name.FindLastChar(TEXT('.'), Dot))
	{
		Name.RightChopInline(Dot + 1);
	}
	return FText::FromString(Name);
}

const UDispatchRadioLines* UDispatchSubsystem::GetRadioLines() const
{
	return RadioLines ? RadioLines.Get() : GetDefault<UDispatchRadioLines>();
}

FText UDispatchSubsystem::FormatLine(const FText& Pattern, FName AgentId, const FDispatchMissionTarget* Target, float Amount, const FText& ResourceOverride) const
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Agent"), GetAgentDisplayName(AgentId));
	Args.Add(TEXT("Zone"), Target ? (Target->ZoneName.IsEmpty() ? ShortTagName(Target->Zone) : Target->ZoneName) : FText::GetEmpty());
	Args.Add(TEXT("Resource"), !ResourceOverride.IsEmpty() ? ResourceOverride : (Target ? GetRadioLines()->GetResourceName(Target->Resource) : FText::GetEmpty()));
	FNumberFormattingOptions Format;
	Format.MaximumFractionalDigits = 1;
	Args.Add(TEXT("Amount"), FText::AsNumber(Amount, &Format));
	return FText::Format(Pattern, Args);
}

void UDispatchSubsystem::SayLine(const FGuid& MissionId, FName AgentId, const TArray<FDispatchRadioLine>& Lines, FRandomStream& Rng, FGameplayTag Kind, float Amount, FName SubjectAgentId, const FText& ResourceOverride)
{
	if (Lines.Num() == 0)
	{
		return;
	}
	const FDispatchRadioLine& Line = Lines[Rng.RandRange(0, Lines.Num() - 1)];
	const FDispatchActiveMission* M = FindMissionMutable(MissionId);
	const FDispatchMissionTarget Target = M ? M->target : FDispatchMissionTarget();
	const FText Text = FormatLine(Line.Text, SubjectAgentId.IsNone() ? AgentId : SubjectAgentId, M ? &Target : nullptr, Amount, ResourceOverride);
	AddLog(MissionId, AgentId, Text, Kind, Line.Voice);
}

void UDispatchSubsystem::AddLog(const FGuid& MissionId, FName AgentId, const FText& Text, FGameplayTag Kind, const TSoftObjectPtr<USoundBase>& Voice)
{
	if (Text.IsEmpty())
	{
		return;
	}
	FDispatchLogEntry Entry;
	Entry.Time = ElapsedSeconds;
	Entry.MissionId = MissionId;
	Entry.AgentId = AgentId;
	Entry.Text = Text;
	Entry.Kind = Kind.IsValid() ? Kind : DispatchTags::Log_System;
	Entry.Voice = Voice;

	RadioLog.Add(Entry);
	TrimLog();
	if (FDispatchActiveMission* M = FindMissionMutable(MissionId))
	{
		M->log.Add(Entry);
		if (M->log.Num() > DispatchPrivate::MaxMissionLog)
		{
			M->log.RemoveAt(0, M->log.Num() - DispatchPrivate::MaxMissionLog);
		}
	}
	UE_LOG(LogDispatch, Log, TEXT("[Dispatch][%s] %s: %s"), *Entry.Kind.ToString(), *GetAgentDisplayName(AgentId).ToString(), *Text.ToString());
	OnLogEntry.Broadcast(Entry);
}

void UDispatchSubsystem::TrimLog()
{
	const int32 Max = FMath::Max(10, GetDefault<UDispatchSettings>()->MaxLogEntries);
	if (RadioLog.Num() > Max)
	{
		RadioLog.RemoveAt(0, RadioLog.Num() - Max);
	}
}

void UDispatchSubsystem::PublishGameplayEvent(FGameplayTag EventTag, FName AgentId, FGameplayTag Zone, FGameplayTag Extra) const
{
	if (!EventTag.IsValid() || !GetDefault<UDispatchSettings>()->bPublishGameplayEvents)
	{
		return;
	}
	const UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	FEventContext Context;
	Context.EventTag = EventTag;
	if (APawn* Pawn = GetAgentPawn(AgentId))
	{
		Context.Sender = Pawn;
		Context.Instigator = Pawn;
		Context.Location = Pawn->GetActorLocation();
	}
	if (const UWorld* World = GI->GetWorld())
	{
		Context.WorldTimeSeconds = World->GetTimeSeconds();
	}
	if (Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Zone);
	}
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	Bus->Broadcast(EventTag, Context);
}

// =============================================================================================
// Services

void UDispatchSubsystem::SetZoneService(UDispatchZoneService* Service)
{
	ZoneService = Service ? Service : NewObject<UDispatchZoneService>(this);
	ZoneService->Dispatch = this;
}

void UDispatchSubsystem::SetLoadoutService(UDispatchLoadoutService* Service)
{
	LoadoutService = Service ? Service : NewObject<UDispatchLoadoutService>(this);
	LoadoutService->Dispatch = this;
}

// =============================================================================================
// Save

FDispatchSaveData UDispatchSubsystem::ExportSaveData() const
{
	FDispatchSaveData Data;
	Data.ElapsedSeconds = ElapsedSeconds;
	Data.Day = Day;
	Data.Crew = Crew;
	Data.StockpileResources = StockpileResources;
	Data.StockpileItems = StockpileItems;
	Data.Reports = Reports;
	Data.OfferCounter = OfferCounter;
	Data.CompletedOnce = CompletedOnce;

	const int32 LogKeep = FMath::Min(RadioLog.Num(), 50);
	for (int32 i = RadioLog.Num() - LogKeep; i < RadioLog.Num(); ++i)
	{
		Data.Log.Add(RadioLog[i]);
	}

	for (const FDispatchActiveMission& M : Missions)
	{
		if (M.IsFinished())
		{
			continue;
		}
		FDispatchMissionSaveData& S = Data.Missions.AddDefaulted_GetRef();
		S.MissionId = M.missionId;
		S.SourceOfferId = M.sourceOfferId;
		S.Definition = M.definition.Get();
		S.Mode = M.missionMode;
		S.Location = M.missionLocation;
		S.Target = M.target;
		S.Difficulty = M.difficulty;
		S.WorldLocation = M.worldLocation;
		S.SuccessChance01 = M.successChance01;
		S.SuccessModifier01 = M.successModifier01;
		S.AgentIds = M.agentIds;
		S.ActiveAgentIds = M.activeAgentIds;
		S.State = M.state;
		S.Outcome = M.outcome;
		S.StageTime = M.stageTime;
		S.StageDuration = M.stageDuration;
		S.Seed = M.seed;
		S.Haul = M.haul;
		S.Log = M.log;
		S.Casualties = M.casualties;
		S.FiredEventIds = M.firedEventIds;
		S.StartTime = M.startTime;
		S.bRecalled = M.bRecalled;
	}
	return Data;
}

void UDispatchSubsystem::ImportSaveData(const FDispatchSaveData& Data)
{
	Offers.Reset();
	Missions.Reset();
	PauseReasons.Reset();
	LowSupplyAlerted.Reset();

	ElapsedSeconds = Data.ElapsedSeconds;
	Day = FMath::Max(1, Data.Day);
	Crew = Data.Crew;
	StockpileResources = Data.StockpileResources;
	StockpileItems = Data.StockpileItems;
	Reports = Data.Reports;
	RadioLog = Data.Log;
	OfferCounter = Data.OfferCounter;
	CompletedOnce = Data.CompletedOnce;

	for (const FDispatchMissionSaveData& S : Data.Missions)
	{
		UDispatchMissionDefinition* Def = S.Definition.LoadSynchronous();
		if (!Def)
		{
			UE_LOG(LogDispatch, Warning, TEXT("[Dispatch] Saved mission %s lost its definition: team sent home."), *S.MissionId.ToString());
			continue;
		}
		FDispatchActiveMission& M = Missions.AddDefaulted_GetRef();
		M.missionId = S.MissionId;
		M.sourceOfferId = S.SourceOfferId;
		M.definition = Def;
		M.missionMode = S.Mode;
		M.missionLocation = S.Location;
		M.target = S.Target;
		M.difficulty = S.Difficulty;
		M.worldLocation = S.WorldLocation;
		M.successChance01 = S.SuccessChance01;
		M.successModifier01 = S.SuccessModifier01;
		M.agentIds = S.AgentIds;
		M.activeAgentIds = S.ActiveAgentIds;
		M.state = S.State;
		M.outcome = S.Outcome;
		M.stageTime = S.StageTime;
		M.stageDuration = S.StageDuration;
		M.seed = S.Seed;
		M.haul = S.Haul;
		M.log = S.Log;
		M.casualties = S.Casualties;
		M.firedEventIds = S.FiredEventIds;
		M.startTime = S.StartTime;
		M.bRecalled = S.bRecalled;
		for (const FName& Id : M.agentIds)
		{
			if (const UDispatchAgentProfile* Profile = GetAgentProfile(Id))
			{
				M.assignedProfiles.AddUnique(const_cast<UDispatchAgentProfile*>(Profile));
			}
		}

		// Events of the current stage are rolled again; those already past are dropped.
		RollStageEvents(M, StageOf(M.state));
		const float Now = M.stageTime;
		M.pendingEvents.RemoveAll([Now](const FDispatchPendingEvent& P) { return P.TriggerAtStageTime < Now; });
	}

	// Agents marked out on a mission that no longer exists come home.
	for (FDispatchAgentState& Agent : Crew)
	{
		if (Agent.Status == EDispatchAgentStatus::OnMission && !FindMissionMutable(Agent.CurrentMissionId))
		{
			Agent.Status = EDispatchAgentStatus::Available;
			Agent.CurrentMissionId.Invalidate();
		}
	}

	// Crew members whose body stands in the level but who were added after the save.
	for (const TPair<FName, TWeakObjectPtr<APawn>>& Pair : AgentPawns)
	{
		if (!FindAgent(Pair.Key))
		{
			if (const APawn* Pawn = Pair.Value.Get())
			{
				if (const UDispatchAgentComponent* Agent = Pawn->FindComponentByClass<UDispatchAgentComponent>())
				{
					RegisterAgentProfile(Agent->GetProfile(), Agent->JoinsCrewOnBeginPlay());
				}
			}
		}
	}

	ScheduleNextOffer();
	OnRestored.Broadcast();
	OnPausedChanged.Broadcast(false);
}

FInstancedStruct UDispatchSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(ExportSaveData());
}

void UDispatchSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FDispatchSaveData* Data = InState.GetPtr<FDispatchSaveData>())
	{
		ImportSaveData(*Data);
	}
}

#undef LOCTEXT_NAMESPACE
