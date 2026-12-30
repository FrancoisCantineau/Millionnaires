#include "MissionObjectiveComponent.h"

#include "MissionRunSubsystem.h"
#include "Engine/World.h"

UMissionObjectiveComponent::UMissionObjectiveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMissionObjectiveComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UMissionRunSubsystem* Missions = GetMissions())
	{
		Missions->OnMissionStateChanged.AddDynamic(this, &UMissionObjectiveComponent::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.AddDynamic(this, &UMissionObjectiveComponent::HandleObjectiveCompleted);
		PlacedTag = ObjectiveTag;
		Missions->AddPlacedObjective(PlacedTag);
	}
	RefreshPending();
}

void UMissionObjectiveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMissionRunSubsystem* Missions = GetMissions())
	{
		Missions->OnMissionStateChanged.RemoveDynamic(this, &UMissionObjectiveComponent::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.RemoveDynamic(this, &UMissionObjectiveComponent::HandleObjectiveCompleted);
		Missions->RemovePlacedObjective(PlacedTag);
	}
	Super::EndPlay(EndPlayReason);
}

bool UMissionObjectiveComponent::CompleteObjective()
{
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Missions || !Missions->IsObjectivePending(ObjectiveTag))
	{
		return false;
	}
	Missions->CompleteObjective(ObjectiveTag);
	return true;
}

bool UMissionObjectiveComponent::IsPending() const
{
	const UMissionRunSubsystem* Missions = GetMissions();
	return Missions && Missions->IsObjectivePending(ObjectiveTag);
}

void UMissionObjectiveComponent::HandleMissionStateChanged(UMissionDefinition*, EMissionRunState)
{
	RefreshPending();
}

void UMissionObjectiveComponent::HandleObjectiveCompleted(UMissionDefinition*, FGameplayTag)
{
	RefreshPending();
}

void UMissionObjectiveComponent::RefreshPending()
{
	const bool bPending = IsPending();
	if (bPending != bWasPending)
	{
		bWasPending = bPending;
		OnPendingChanged.Broadcast(bPending);
	}
}

UMissionRunSubsystem* UMissionObjectiveComponent::GetMissions() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
}
