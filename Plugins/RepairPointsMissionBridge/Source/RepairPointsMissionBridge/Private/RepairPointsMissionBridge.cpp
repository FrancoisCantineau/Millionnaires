#include "RepairPointsMissionBridge.h"

#include "MissionObjectiveComponent.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace RepairPointsMissionPrivate
{
	static const FName Source(TEXT("Mission"));
}

bool URepairPointsMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnMissionStateChanged.AddDynamic(this, &URepairPointsMissionBridge::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.AddDynamic(this, &URepairPointsMissionBridge::HandleObjectiveCompleted);
	}
	if (URepairPointsSubsystem* Points = InWorld.GetSubsystem<URepairPointsSubsystem>())
	{
		RegisteredHandle = Points->OnPointRegistered.AddUObject(this, &URepairPointsMissionBridge::HandlePointRegistered);
		RepairedHandle = Points->OnPointRepaired.AddUObject(this, &URepairPointsMissionBridge::HandlePointRepaired);
	}
	RefreshAll();
}

void URepairPointsMissionBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr)
	{
		Missions->OnMissionStateChanged.RemoveDynamic(this, &URepairPointsMissionBridge::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.RemoveDynamic(this, &URepairPointsMissionBridge::HandleObjectiveCompleted);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->OnPointRegistered.Remove(RegisteredHandle);
		Points->OnPointRepaired.Remove(RepairedHandle);
	}
	Super::Deinitialize();
}

UMissionObjectiveComponent* URepairPointsMissionBridge::FindObjective(const URepairPointComponent* Point)
{
	const AActor* Owner = Point ? Point->GetOwner() : nullptr;
	if (!Owner)
	{
		return nullptr;
	}
	// Several of each on one actor (a cabinet with three relays): the tags pair them.
	TArray<UMissionObjectiveComponent*> Objectives;
	Owner->GetComponents(Objectives);
	for (UMissionObjectiveComponent* Objective : Objectives)
	{
		if (Objective->ObjectiveTag == Point->RepairTag)
		{
			return Objective;
		}
	}
	return Objectives.Num() == 1 && !Point->RepairTag.IsValid() ? Objectives[0] : nullptr;
}

void URepairPointsMissionBridge::HandleMissionStateChanged(UMissionDefinition* /*Mission*/, EMissionRunState /*NewState*/)
{
	RefreshAll();
}

void URepairPointsMissionBridge::HandleObjectiveCompleted(UMissionDefinition* /*Mission*/, FGameplayTag /*ObjectiveTag*/)
{
	RefreshAll();
}

void URepairPointsMissionBridge::HandlePointRegistered(URepairPointComponent* Point)
{
	RefreshPoint(Point);
}

void URepairPointsMissionBridge::HandlePointRepaired(URepairPointComponent* Point, AActor* /*Worker*/)
{
	if (UMissionObjectiveComponent* Objective = FindObjective(Point))
	{
		Objective->CompleteObjective();
	}
}

void URepairPointsMissionBridge::RefreshAll()
{
	if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		for (URepairPointComponent* Point : Points->GetPoints())
		{
			RefreshPoint(Point);
		}
	}
}

void URepairPointsMissionBridge::RefreshPoint(URepairPointComponent* Point)
{
	if (const UMissionObjectiveComponent* Objective = FindObjective(Point))
	{
		Point->SetNeeded(RepairPointsMissionPrivate::Source, Objective->IsPending());
	}
}
