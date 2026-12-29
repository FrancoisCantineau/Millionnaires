// UDispatchSubsystem: Crew.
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
		return GameText::Get(TEXT("Dispatch.ControlRoom"), LOCTEXT("ControlRoom", "Control room"));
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
		OutReason = GameText::Get(TEXT("Dispatch.Why.UnknownAgent"), LOCTEXT("UnknownAgent", "Unknown crew member."));
		return false;
	}
	switch (Agent->Status)
	{
	case EDispatchAgentStatus::OnMission: OutReason = GameText::Get(TEXT("Dispatch.Why.OnMission"), LOCTEXT("OnMission", "Out on a mission.")); return false;
	case EDispatchAgentStatus::Recovering: OutReason = GameText::Get(TEXT("Dispatch.Why.Recovering"), LOCTEXT("Recovering", "Recovering from wounds.")); return false;
	case EDispatchAgentStatus::Missing: OutReason = GameText::Get(TEXT("Dispatch.Why.Missing"), LOCTEXT("Missing", "Missing.")); return false;
	case EDispatchAgentStatus::Dead: OutReason = GameText::Get(TEXT("Dispatch.Why.Dead"), LOCTEXT("Dead", "Dead.")); return false;
	case EDispatchAgentStatus::NotRecruited: OutReason = GameText::Get(TEXT("Dispatch.Why.NotRecruited"), LOCTEXT("NotRecruited", "Not in the crew.")); return false;
	case EDispatchAgentStatus::Resting: OutReason = GameText::Get(TEXT("Dispatch.Why.Resting"), LOCTEXT("Resting", "Asleep.")); return false;
	default: break;
	}
	if (Agent->Health01 < Settings->MinHealthToGo01)
	{
		OutReason = GameText::Get(TEXT("Dispatch.Why.TooWounded"), LOCTEXT("TooWounded", "Too badly hurt to go out."));
		return false;
	}
	if (Agent->Stress01 >= Settings->RefuseMissionStress01)
	{
		OutReason = GameText::Get(TEXT("Dispatch.Why.TooStressed"), LOCTEXT("TooStressed", "Refuses to go out: too scared."));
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
		if (CrewService)
		{
			Amount *= FMath::Max(0.f, CrewService->GetStressMultiplier(AgentId));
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
	// Someone came back: everyone breathes a little.
	AddCrewStress(-GetDefault<UDispatchSettings>()->StressReliefOnCrewFound01);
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

		const bool bResting = Agent.Status == EDispatchAgentStatus::Resting;
		Agent.Stress01 = FMath::Max(0.f, Agent.Stress01 - Settings->StressDecayPerDay * (bResting ? Settings->RestStressDecayMultiplier : 1.f) * Days);
		Agent.Fatigue01 = FMath::Max(0.f, Agent.Fatigue01 - Settings->FatigueDecayPerDay * (bResting ? Settings->RestFatigueDecayMultiplier : 1.f) * Days);
		if (bResting && ElapsedSeconds >= Agent.RestUntilSeconds)
		{
			Agent.Status = Agent.Health01 < Settings->RecoveryHealthThreshold01 ? EDispatchAgentStatus::Recovering : EDispatchAgentStatus::Available;
		}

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

#undef LOCTEXT_NAMESPACE
