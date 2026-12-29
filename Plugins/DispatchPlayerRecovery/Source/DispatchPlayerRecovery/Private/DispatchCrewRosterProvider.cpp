#include "DispatchCrewRosterProvider.h"

#include "CrewRelaySubsystem.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchServices.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "DispatchPlayerRecoverySettings.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "DispatchPlayerRecovery"

bool UDispatchCrewRosterProvider::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UDispatchCrewRosterProvider::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		Relay->SetRosterProvider(this);
	}

	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		Dispatch->OnAgentChanged.AddUniqueDynamic(this, &UDispatchCrewRosterProvider::HandleAgentChanged);
	}
}

void UDispatchCrewRosterProvider::Deinitialize()
{
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		Dispatch->OnAgentChanged.RemoveDynamic(this, &UDispatchCrewRosterProvider::HandleAgentChanged);
	}
	// Leaving the level: whoever the player controlled walks back in (the Dispatch outlives the world).
	ReleaseFieldMember();
	Super::Deinitialize();
}

UDispatchSubsystem* UDispatchCrewRosterProvider::GetDispatch() const
{
	return UDispatchSubsystem::Get(GetWorld());
}

void UDispatchCrewRosterProvider::ReleaseFieldMember()
{
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (Dispatch && !FieldMember.IsNone())
	{
		Dispatch->SetAgentInField(FieldMember, false);
	}
	FieldMember = NAME_None;
}

void UDispatchCrewRosterProvider::HandleAgentChanged(FName AgentId)
{
	// A rescue team brought someone back while their body still lies in the level.
	const UDispatchSubsystem* Dispatch = GetDispatch();
	UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld());
	FDispatchAgentState State;
	if (Dispatch && Relay && AgentId != FieldMember && Dispatch->GetAgentState(AgentId, State) && State.IsInCrew())
	{
		Relay->ForgetBody(AgentId);
	}
}

TArray<FDispatchAgentState> UDispatchCrewRosterProvider::GetFreeMembers(FName ExcludedCrewId) const
{
	TArray<FDispatchAgentState> Free;
	const UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Dispatch)
	{
		return Free;
	}
	for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
	{
		FText Reason;
		// CanAgentGo excludes missing, dead, away, recovering, too hurt and too scared members.
		if (Agent.AgentId != ExcludedCrewId && Dispatch->CanAgentGo(Agent.AgentId, Reason))
		{
			Free.Add(Agent);
		}
	}
	Free.StableSort([](const FDispatchAgentState& A, const FDispatchAgentState& B)
	{
		return A.Health01 * 0.6f + (1.f - A.Stress01) * 0.4f > B.Health01 * 0.6f + (1.f - B.Stress01) * 0.4f;
	});
	return Free;
}

void UDispatchCrewRosterProvider::GetRelayCandidates_Implementation(FName ExcludedCrewId, TArray<FCrewRelayCandidate>& OutCandidates)
{
	OutCandidates.Reset();
	const UDispatchSubsystem* Dispatch = GetDispatch();
	UDispatchCrewService* Service = Dispatch ? Dispatch->GetCrewService() : nullptr;
	auto Percent = [](float Value01) { return FText::AsNumber(FMath::RoundToInt(Value01 * 100.f)); };
	for (const FDispatchAgentState& Agent : GetFreeMembers(ExcludedCrewId))
	{
		FCrewRelayCandidate& Candidate = OutCandidates.AddDefaulted_GetRef();
		Candidate.CrewId = Agent.AgentId;
		Candidate.DisplayName = Dispatch->GetAgentDisplayName(Agent.AgentId);
		if (const UDispatchAgentProfile* Profile = Dispatch->GetAgentProfile(Agent.AgentId))
		{
			Candidate.PawnClass = Profile->PlayablePawnClass.LoadSynchronous();
		}
		Candidate.Lines.Add(FText::Format(GameText::Get(TEXT("Crew.Relay.State"), LOCTEXT("State", "Health {0}, fear {1}, fatigue {2}")),
			Percent(Agent.Health01), Percent(Agent.Stress01), Percent(Agent.Fatigue01)));
		if (Service)
		{
			TArray<FDispatchAgentTrait> Traits;
			Service->DescribeAgent(Agent.AgentId, nullptr, FDispatchMissionTarget(), TArray<FName>(), Candidate.Title, Traits);
			for (const FDispatchAgentTrait& Trait : Traits)
			{
				// Friendships do not matter to someone who goes alone.
				if (!Trait.Description.IsEmpty())
				{
					Candidate.Lines.Add(FText::Format(INVTEXT("{0} {1}. {2}"), FText::FromString(Trait.Good < 0 ? TEXT("-") : TEXT("+")), Trait.Name, Trait.Description));
				}
			}
		}
	}
}

bool UDispatchCrewRosterProvider::GetNextRelayMember_Implementation(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName)
{
	OutCrewId = NAME_None;
	OutPawnClass = nullptr;
	OutDisplayName = FText::GetEmpty();

	const UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Dispatch)
	{
		return false;
	}
	const TArray<FDispatchAgentState> Free = GetFreeMembers(ExcludedCrewId);
	if (Free.Num() == 0)
	{
		return false;
	}
	OutCrewId = Free[0].AgentId;
	OutDisplayName = Dispatch->GetAgentDisplayName(OutCrewId);
	if (const UDispatchAgentProfile* Profile = Dispatch->GetAgentProfile(OutCrewId))
	{
		OutPawnClass = Profile->PlayablePawnClass.LoadSynchronous();
	}
	return true;
}

void UDispatchCrewRosterProvider::NotifyMemberDown_Implementation(FName CrewId, FVector BodyLocation)
{
	if (FieldMember == CrewId)
	{
		FieldMember = NAME_None;
	}
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (!Dispatch)
	{
		return;
	}
	// The character of the first hours: the Dispatch meets them now.
	FDispatchAgentState State;
	if (!Dispatch->GetAgentState(CrewId, State))
	{
		UDispatchAgentProfile* Profile = GetDefault<UDispatchPlayerRecoverySettings>()->PlayerProfile.LoadSynchronous();
		if (Profile && Profile->GetAgentIdOrName() == CrewId)
		{
			Dispatch->RegisterAgentProfile(Profile, /*bInCrew*/ false);
		}
	}
	UDispatchZoneService* Zones = Dispatch->GetZoneService();
	const FGameplayTag Zone = Zones ? Zones->FindZoneAtLocation(BodyLocation) : FGameplayTag();
	// Missing, not dead: the body can still be brought back.
	Dispatch->LoseAgent(CrewId, FGuid(), /*bDead*/ false, Zone);
}

void UDispatchCrewRosterProvider::NotifyMemberRecovered_Implementation(FName CrewId)
{
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		Dispatch->ReturnMissingAgent(CrewId, GetDefault<UDispatchPlayerRecoverySettings>()->RecoveredHealth01);
	}
}

float UDispatchCrewRosterProvider::GetMemberHealth01_Implementation(FName CrewId)
{
	const UDispatchSubsystem* Dispatch = GetDispatch();
	FDispatchAgentState State;
	return Dispatch && Dispatch->GetAgentState(CrewId, State) ? State.Health01 : 1.f;
}

void UDispatchCrewRosterProvider::NotifyMemberTookOver_Implementation(FName CrewId)
{
	if (FieldMember != CrewId)
	{
		ReleaseFieldMember();
	}
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (Dispatch && Dispatch->SetAgentInField(CrewId, true))
	{
		FieldMember = CrewId;
	}
}

#undef LOCTEXT_NAMESPACE
