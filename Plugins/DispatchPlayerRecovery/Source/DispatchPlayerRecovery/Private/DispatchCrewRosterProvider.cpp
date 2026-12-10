#include "DispatchCrewRosterProvider.h"

#include "CrewRelaySubsystem.h"
#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"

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

	UGameInstance* GI = InWorld.GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	// Names, not native tags: ShipMission is not a dependency of this bridge.
	static const FName MissionEnds[] = { TEXT("Event.Mission.Succeeded"), TEXT("Event.Mission.Failed"), TEXT("Event.Mission.Aborted") };
	for (const FName& Name : MissionEnds)
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, /*ErrorIfNotFound*/ false);
		if (!Tag.IsValid())
		{
			continue;
		}
		TWeakObjectPtr<UDispatchCrewRosterProvider> WeakThis(this);
		Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext&)
		{
			if (UDispatchCrewRosterProvider* Self = WeakThis.Get())
			{
				Self->ReleaseFieldMembers();
			}
		});
	}
}

void UDispatchCrewRosterProvider::Deinitialize()
{
	// Leaving the level: whoever the player controlled walks back in (the Dispatch outlives the world).
	ReleaseFieldMembers();
	Super::Deinitialize();
}

UDispatchSubsystem* UDispatchCrewRosterProvider::GetDispatch() const
{
	return UDispatchSubsystem::Get(GetWorld());
}

void UDispatchCrewRosterProvider::ReleaseFieldMembers()
{
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		for (const FName& Id : FieldMembers)
		{
			Dispatch->SetAgentInField(Id, false);
		}
	}
	FieldMembers.Reset();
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
	for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
	{
		FText Reason;
		// CanAgentGo excludes missing, dead, away, recovering, too hurt and too scared members.
		if (Agent.AgentId == ExcludedCrewId || !Dispatch->CanAgentGo(Agent.AgentId, Reason))
		{
			continue;
		}
		OutCrewId = Agent.AgentId;
		OutDisplayName = Dispatch->GetAgentDisplayName(Agent.AgentId);
		if (const UDispatchAgentProfile* Profile = Dispatch->GetAgentProfile(Agent.AgentId))
		{
			OutPawnClass = Profile->PlayablePawnClass.LoadSynchronous();
		}
		return true;
	}
	return false;
}

void UDispatchCrewRosterProvider::NotifyMemberDown_Implementation(FName CrewId, FVector BodyLocation)
{
	FieldMembers.Remove(CrewId);
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		// Missing, not dead: the body can still be brought back.
		Dispatch->LoseAgent(CrewId, FGuid(), /*bDead*/ false);
	}
}

void UDispatchCrewRosterProvider::NotifyMemberRecovered_Implementation(FName CrewId)
{
	if (UDispatchSubsystem* Dispatch = GetDispatch())
	{
		Dispatch->ReturnMissingAgent(CrewId, RecoveredHealth01);
	}
}

void UDispatchCrewRosterProvider::NotifyMemberTookOver_Implementation(FName CrewId)
{
	UDispatchSubsystem* Dispatch = GetDispatch();
	if (Dispatch && Dispatch->SetAgentInField(CrewId, true))
	{
		FieldMembers.AddUnique(CrewId);
	}
}
