#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionRunSubsystem.h"
#include "RepairPointsMissionBridge.generated.h"

class UMissionObjectiveComponent;
class URepairPointComponent;

/**
 * PROJECT GLUE between RepairPoints and ShipMission, for the actors that carry both a repair point
 * and a Mission Objective component (the objective also gives the ship map its marker and route):
 * - broken while the running mission waits for that objective;
 * - once repaired, the objective is completed.
 * An actor without the objective component can still be an objective: list Event.Repair.Done with the
 * point's Repair Tag in the mission's Event Objectives.
 * Disable this plugin: call CompleteObjective from the repaired object's Blueprint instead.
 */
UCLASS()
class REPAIRPOINTSMISSIONBRIDGE_API URepairPointsMissionBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	UFUNCTION()
	void HandleObjectiveCompleted(UMissionDefinition* Mission, FGameplayTag ObjectiveTag);

	void HandlePointRegistered(URepairPointComponent* Point);
	void HandlePointRepaired(URepairPointComponent* Point, AActor* Worker);

	void RefreshAll();
	static void RefreshPoint(URepairPointComponent* Point);
	static UMissionObjectiveComponent* FindObjective(const URepairPointComponent* Point);

	FDelegateHandle RegisteredHandle;
	FDelegateHandle RepairedHandle;
};
