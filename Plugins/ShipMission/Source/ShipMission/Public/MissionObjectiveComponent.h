#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "MissionRunSubsystem.h"
#include "MissionObjectiveComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMissionObjectiveRelevanceChanged, bool, bIsPending);

/**
 * Put it on the thing to repair (BP_RepairableEquipment, an electrical cabinet...).
 * When the repair is done in Blueprint, call CompleteObjective. OnPendingChanged tells the
 * Blueprint when this objective becomes part of a running mission (show a marker, sparks...)
 * and when it stops being so.
 */
UCLASS(ClassGroup = (Mission), meta = (BlueprintSpawnableComponent))
class SHIPMISSION_API UMissionObjectiveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMissionObjectiveComponent();

	/** Must be listed in the mission's ObjectiveTags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FGameplayTag ObjectiveTag;

	/** Marks the objective as done for the running mission. Returns false if it was not pending. */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	bool CompleteObjective();

	/** True while a running mission waits for this objective. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool IsPending() const;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionObjectiveRelevanceChanged OnPendingChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleMissionStateChanged(UMissionDefinition* Mission, EMissionRunState NewState);

	UFUNCTION()
	void HandleObjectiveCompleted(UMissionDefinition* Mission, FGameplayTag CompletedTag);

	void RefreshPending();

	UMissionRunSubsystem* GetMissions() const;

	bool bWasPending = false;

	/** The tag it was announced with (ObjectiveTag could change while playing). */
	FGameplayTag PlacedTag;
};
