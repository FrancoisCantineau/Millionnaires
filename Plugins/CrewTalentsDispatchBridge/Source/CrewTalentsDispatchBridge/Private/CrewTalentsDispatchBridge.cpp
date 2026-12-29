#include "CrewTalentsDispatchBridge.h"

#include "CrewTalentsSettings.h"
#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Dispatch/Core/DispatchSettings.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "Dispatch/Missions/DispatchMissionDefinition.h"
#include "Engine/World.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "CrewTalentsDispatchBridge"

namespace CrewTalentsDispatchPrivate
{
	static float GetOutcomeShare(EDispatchMissionOutcome Outcome)
	{
		switch (Outcome)
		{
		case EDispatchMissionOutcome::Success: return 1.f;
		case EDispatchMissionOutcome::Partial: return 0.7f;
		case EDispatchMissionOutcome::Failure: return 0.4f;
		default: return 0.f;
		}
	}

	static bool IsBack(const FDispatchCasualty& Line)
	{
		return Line.Status == EDispatchAgentStatus::Available || Line.Status == EDispatchAgentStatus::Recovering || Line.Status == EDispatchAgentStatus::Resting;
	}
}

// ---- Service ------------------------------------------------------------------------------------

UCrewTalentsSubsystem* UCrewTalentsDispatchService::GetTalents() const
{
	return UCrewTalentsSubsystem::Get(Dispatch);
}

FGameplayTagContainer UCrewTalentsDispatchService::GetContext(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target)
{
	FGameplayTagContainer Context = Target.ZoneTraits;
	if (Definition && Definition->missionType.IsValid())
	{
		Context.AddTag(Definition->missionType);
	}
	return Context;
}

void UCrewTalentsDispatchService::GetChanceTerms_Implementation(const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& AgentIds, TArray<FDispatchChanceTerm>& OutTerms)
{
	if (const UCrewTalentsSubsystem* Talents = GetTalents())
	{
		for (const FCrewReason& Reason : Talents->GetTeamReasons(AgentIds, GetContext(Definition, Target)))
		{
			FDispatchChanceTerm& Term = OutTerms.AddDefaulted_GetRef();
			Term.Label = Reason.Name;
			Term.Value01 = Reason.Chance01;
		}
	}
}

float UCrewTalentsDispatchService::GetDurationMultiplier_Implementation(const FDispatchActiveMission& Mission, EDispatchMissionState Stage)
{
	const UCrewTalentsSubsystem* Talents = GetTalents();
	const TArray<FName>& Team = Mission.activeAgentIds;
	if (!Talents || Team.Num() == 0)
	{
		return 1.f;
	}
	const FGameplayTagContainer Context = GetContext(Mission.definition, Mission.target);
	if (Stage == EDispatchMissionState::Working)
	{
		// Everybody works: the average of the team.
		float Sum = 0.f;
		for (const FName& Id : Team)
		{
			Sum += Talents->GetStatInTeam(Id, CrewTalentsTags::Stat_WorkSpeed, Context, Team);
		}
		return Team.Num() / FMath::Max(0.05f, Sum);
	}
	if (Stage == EDispatchMissionState::Traveling || Stage == EDispatchMissionState::Returning)
	{
		// One knows the way, but nobody is left behind: halfway between the best and the slowest.
		float Best = 0.f;
		float Slowest = TNumericLimits<float>::Max();
		for (const FName& Id : Team)
		{
			const float Speed = Talents->GetStatInTeam(Id, CrewTalentsTags::Stat_TravelSpeed, Context, Team);
			Best = FMath::Max(Best, Speed);
			Slowest = FMath::Min(Slowest, Speed);
		}
		return 2.f / FMath::Max(0.05f, Best + Slowest);
	}
	return 1.f;
}

float UCrewTalentsDispatchService::GetStatNow(FName AgentId, const FGameplayTag& Stat) const
{
	const UCrewTalentsSubsystem* Talents = GetTalents();
	if (!Talents || !Dispatch)
	{
		return 1.f;
	}
	FDispatchAgentState Agent;
	FDispatchActiveMission Mission;
	if (Dispatch->GetAgentState(AgentId, Agent) && Dispatch->TryGetActiveMission(Agent.CurrentMissionId, Mission))
	{
		return Talents->GetStatInTeam(AgentId, Stat, GetContext(Mission.definition, Mission.target), Mission.activeAgentIds);
	}
	// Aboard: neither alone nor in a team, only what is always true of them.
	return Talents->GetStat(AgentId, Stat, FGameplayTagContainer());
}

float UCrewTalentsDispatchService::GetDamageMultiplier_Implementation(FName AgentId)
{
	return GetStatNow(AgentId, CrewTalentsTags::Stat_DamageTaken);
}

float UCrewTalentsDispatchService::GetStressMultiplier_Implementation(FName AgentId)
{
	return GetStatNow(AgentId, CrewTalentsTags::Stat_StressTaken);
}

float UCrewTalentsDispatchService::GetCarryMultiplier_Implementation(FName AgentId)
{
	return GetStatNow(AgentId, CrewTalentsTags::Stat_Carry);
}

void UCrewTalentsDispatchService::DescribeAgent_Implementation(FName AgentId, const UDispatchMissionDefinition* Definition, const FDispatchMissionTarget& Target, const TArray<FName>& Team, FText& OutTitle, TArray<FDispatchAgentTrait>& OutTraits)
{
	Super::DescribeAgent_Implementation(AgentId, Definition, Target, Team, OutTitle, OutTraits);
	const UCrewTalentsSubsystem* Talents = GetTalents();
	if (!Talents || !Dispatch)
	{
		return;
	}
	const TArray<const FCrewTalent*> Known = Talents->GetTalents(AgentId);
	if (Known.Num() == 0)
	{
		return;
	}
	const FText Job = Talents->GetJobName(AgentId);
	OutTitle = FText::Format(GameText::Get(TEXT("CrewTalentsDispatch.Title"), LOCTEXT("Title", "{0}, level {1}")),
		Job.IsEmpty() ? OutTitle : Job, FText::AsNumber(Talents->GetLevel(AgentId)));

	const FGameplayTagContainer Where = UCrewTalentsSubsystem::WithTeam(GetContext(Definition, Target), Team);
	for (const FCrewTalent* Talent : Known)
	{
		FDispatchAgentTrait& Trait = OutTraits.AddDefaulted_GetRef();
		Trait.Name = Talent->Name;
		Trait.Description = Talent->Description;
		Trait.Good = Talent->IsWeakness() ? -1 : 1;
		Trait.bCountsHere = Definition && Talent->Applies(Where);
	}
	const float BondFrom = GetDefault<UCrewTalentsSettings>()->BondFrom;
	for (const FDispatchAgentState& Other : Dispatch->GetCrew())
	{
		const float Bond = Other.IsInCrew() ? Talents->GetBond(AgentId, Other.AgentId) : 0.f;
		if (Other.AgentId == AgentId || FMath::Abs(Bond) < BondFrom)
		{
			continue;
		}
		FDispatchAgentTrait& Trait = OutTraits.AddDefaulted_GetRef();
		Trait.Name = FText::Format(Bond > 0.f
			? GameText::Get(TEXT("CrewTalentsDispatch.Friend"), LOCTEXT("Friend", "Friend: {0}"))
			: GameText::Get(TEXT("CrewTalentsDispatch.Rival"), LOCTEXT("Rival", "Rival: {0}")), Dispatch->GetAgentDisplayName(Other.AgentId));
		Trait.Good = Bond > 0.f ? 1 : -1;
		Trait.bCountsHere = Team.Contains(AgentId) && Team.Contains(Other.AgentId);
	}
}

// ---- Bridge -------------------------------------------------------------------------------------

bool UCrewTalentsDispatchBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsDispatchBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(&InWorld);
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(&InWorld);
	if (!Dispatch || !Talents)
	{
		return;
	}
	Service = NewObject<UCrewTalentsDispatchService>(this);
	Dispatch->SetCrewService(Service);
	Dispatch->OnMissionFinished.AddDynamic(this, &UCrewTalentsDispatchBridge::HandleMissionFinished);
	Dispatch->OnRestored.AddDynamic(this, &UCrewTalentsDispatchBridge::HandleRestored);
	LevelHandle = Talents->OnLevelUp.AddUObject(this, &UCrewTalentsDispatchBridge::HandleLevelUp);
	InjuryHandle = Talents->OnInjured.AddUObject(this, &UCrewTalentsDispatchBridge::HandleInjured);
	LastSeconds = Dispatch->GetElapsedSeconds();
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCrewTalentsDispatchBridge::Refresh), 2.f, true, 0.5f);
}

void UCrewTalentsDispatchBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld()))
	{
		Dispatch->OnMissionFinished.RemoveDynamic(this, &UCrewTalentsDispatchBridge::HandleMissionFinished);
		Dispatch->OnRestored.RemoveDynamic(this, &UCrewTalentsDispatchBridge::HandleRestored);
		// The next level may already have put its own.
		if (Service && Dispatch->GetCrewService() == Service)
		{
			Dispatch->SetCrewService(nullptr);
		}
	}
	if (UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld()))
	{
		Talents->OnLevelUp.Remove(LevelHandle);
		Talents->OnInjured.Remove(InjuryHandle);
	}
	Service = nullptr;
	Super::Deinitialize();
}

void UCrewTalentsDispatchBridge::HandleRestored()
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld());
	LastSeconds = Dispatch ? Dispatch->GetElapsedSeconds() : 0.0;
}

void UCrewTalentsDispatchBridge::Refresh()
{
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld());
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld());
	if (!Dispatch || !Talents)
	{
		return;
	}
	const double Now = Dispatch->GetElapsedSeconds();
	Talents->PassDays(static_cast<float>(FMath::Max(0.0, Now - LastSeconds)) / FMath::Max(60.f, GetDefault<UDispatchSettings>()->SecondsPerDay));
	LastSeconds = Now;

	FDispatchAgentState Agent;
	const bool bKnown = Dispatch->GetAgentState(Talents->GetControlled(), Agent);
	Talents->SetCondition(bKnown ? Agent.Fatigue01 : 0.f, bKnown ? Agent.Stress01 : 0.f);
}

void UCrewTalentsDispatchBridge::HandleMissionFinished(const FDispatchMissionReport& Report)
{
	using namespace CrewTalentsDispatchPrivate;
	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld());
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld());
	if (!Dispatch || !Talents)
	{
		return;
	}
	const UCrewTalentsDispatchSettings* Settings = GetDefault<UCrewTalentsDispatchSettings>();
	TArray<FName> Back;
	for (const FDispatchCasualty& Line : Report.Casualties)
	{
		if (IsBack(Line))
		{
			Back.Add(Line.AgentId);
			if (Report.Definition)
			{
				Talents->AddExperience(Line.AgentId, Report.Definition->experience * GetOutcomeShare(Report.Outcome));
			}
			if (Line.HealthLost01 >= Settings->InjuryFromHealthLost01)
			{
				Talents->Injure(Line.AgentId, static_cast<int32>(GetTypeHash(Report.MissionId) ^ GetTypeHash(Line.AgentId.ToString())));
			}
			continue;
		}
		// Lost: their friends take it harder than the others.
		for (const FDispatchAgentState& Other : Dispatch->GetCrew())
		{
			const float Bond = Other.AgentId != Line.AgentId && Other.IsInCrew() ? Talents->GetBond(Other.AgentId, Line.AgentId) : 0.f;
			if (Bond > 0.f)
			{
				Dispatch->AddAgentStress(Other.AgentId, Bond * Settings->GriefStress01);
			}
		}
	}

	float Change = 0.f;
	switch (Report.Outcome)
	{
	case EDispatchMissionOutcome::Success: Change = Settings->BondOnSuccess; break;
	case EDispatchMissionOutcome::Partial: Change = Settings->BondOnSuccess * 0.5f; break;
	case EDispatchMissionOutcome::Failure: Change = -Settings->BondLossOnFailure; break;
	default: break;
	}
	for (int32 A = 0; A < Back.Num(); ++A)
	{
		for (int32 B = A + 1; B < Back.Num(); ++B)
		{
			Talents->AddBond(Back[A], Back[B], Change);
		}
	}
}

void UCrewTalentsDispatchBridge::HandleLevelUp(FName MemberId, int32 Level)
{
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld()))
	{
		Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("CrewTalentsDispatch.Log.LevelUp"), LOCTEXT("LogLevelUp", "{0} is getting better: level {1}.")),
			Dispatch->GetAgentDisplayName(MemberId), FText::AsNumber(Level)), DispatchTags::Log_System);
	}
}

void UCrewTalentsDispatchBridge::HandleInjured(FName MemberId, const FCrewTalent& Injury)
{
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(GetWorld()))
	{
		Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("CrewTalentsDispatch.Log.Injured"), LOCTEXT("LogInjured", "Infirmary: {0}, {1}.")),
			Dispatch->GetAgentDisplayName(MemberId), Injury.Name), DispatchTags::Log_Alert);
	}
}

#undef LOCTEXT_NAMESPACE
