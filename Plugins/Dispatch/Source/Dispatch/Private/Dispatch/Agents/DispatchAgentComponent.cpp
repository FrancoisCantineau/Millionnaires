#include "Dispatch/Agents/DispatchAgentComponent.h"

#include "Dispatch/Agents/DispatchAgentProfile.h"
#include "Dispatch/Core/DispatchCrewTypes.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"

UDispatchAgentComponent::UDispatchAgentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FText UDispatchAgentComponent::GetDisplayName() const
{
	if (Profile && !Profile->DisplayName.IsEmpty())
	{
		return Profile->DisplayName;
	}
	return FText::FromString(GetNameSafe(GetOwner()));
}

UTexture2D* UDispatchAgentComponent::GetPortrait() const
{
	return Profile ? Profile->Portrait.Get() : nullptr;
}

FName UDispatchAgentComponent::GetAgentId() const
{
	return Profile ? Profile->GetAgentIdOrName() : NAME_None;
}

EDispatchAgentStatus UDispatchAgentComponent::GetStatus() const
{
	if (const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		FDispatchAgentState State;
		if (Dispatch->GetAgentState(GetAgentId(), State))
		{
			return State.Status;
		}
	}
	return EDispatchAgentStatus::Available;
}

void UDispatchAgentComponent::BeginPlay()
{
	Super::BeginPlay();

	UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	if (!Dispatch || !Profile)
	{
		return;
	}
	const FName Id = Dispatch->RegisterAgentProfile(Profile, bJoinsCrewOnBeginPlay);
	Dispatch->RegisterAgentPawn(Id, Cast<APawn>(GetOwner()));
	Dispatch->OnAgentChanged.AddDynamic(this, &UDispatchAgentComponent::HandleAgentChanged);

	LastStatus = GetStatus();
	ApplyPresence(LastStatus);
}

void UDispatchAgentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		Dispatch->OnAgentChanged.RemoveDynamic(this, &UDispatchAgentComponent::HandleAgentChanged);
		Dispatch->UnregisterAgentPawn(GetAgentId(), Cast<APawn>(GetOwner()));
	}
	Super::EndPlay(EndPlayReason);
}

void UDispatchAgentComponent::HandleAgentChanged(FName ChangedAgentId)
{
	if (ChangedAgentId != GetAgentId())
	{
		return;
	}
	const EDispatchAgentStatus Status = GetStatus();
	if (Status == LastStatus)
	{
		return;
	}
	LastStatus = Status;
	ApplyPresence(Status);
	OnStatusChanged.Broadcast(Status);
}

void UDispatchAgentComponent::ApplyPresence(EDispatchAgentStatus Status)
{
	AActor* Owner = GetOwner();
	if (!bHideWhileAway || !Owner)
	{
		return;
	}
	// A survivor not hired yet stays where he is (locked room...): only those out there disappear.
	const bool bPresent = Status != EDispatchAgentStatus::OnMission && Status != EDispatchAgentStatus::Missing && Status != EDispatchAgentStatus::Dead;
	Owner->SetActorHiddenInGame(!bPresent);
	Owner->SetActorEnableCollision(bPresent);
}
