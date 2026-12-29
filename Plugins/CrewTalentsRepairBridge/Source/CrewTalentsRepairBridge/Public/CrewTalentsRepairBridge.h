#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsRepairBridge.generated.h"

class AActor;
class URepairPointComponent;

/**
 * PROJECT GLUE between CrewTalents and RepairPoints: work speed of the player's crew member, experience per repair.
 * Disable this plugin: everybody repairs at the same speed.
 */
UCLASS()
class CREWTALENTSREPAIRBRIDGE_API UCrewTalentsRepairBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleRepaired(URepairPointComponent* Point, AActor* Worker);

	/** A Dispatch mission gives about 1. */
	float ExperiencePerRepair = 0.35f;
	FDelegateHandle RepairedHandle;
};
