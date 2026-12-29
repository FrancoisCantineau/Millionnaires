#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "Core/WorldSaveable.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/WorldSubsystem.h"
#include "IncidentDirector.generated.h"

struct FRandomIncidentEntry;

USTRUCT()
struct SHIPWORLD_API FIncidentDirectorSaveData
{
	GENERATED_BODY()

	/** Game seconds before the next attempt. Negative: none planned. */
	UPROPERTY()
	double SecondsLeft = -1.0;
};

/**
 * Makes the ship live on its own: from time to time (ship clock, Project Settings > Ship World >
 * Incidents|Random) a problem from the RandomIncidents list appears in one of its zones, as long
 * as the ship is not already overwhelmed (MaxActiveIncidentsForRandom). Later days unlock harder
 * entries (FromDay). Pause it during scripted sequences with SetPaused.
 */
UCLASS()
class SHIPWORLD_API UIncidentDirector : public UWorldSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ship|Incidents")
	void SetPaused(FName Reason, bool bPaused);

	UFUNCTION(BlueprintPure, Category = "Ship|Incidents")
	bool IsPaused() const { return PauseReasons.Num() > 0; }

	/** Picks and starts a random problem now (ignores the timing, not the limits). True if one started. */
	UFUNCTION(BlueprintCallable, Category = "Ship|Incidents")
	bool TriggerRandomIncident();

	/** Ship time (game seconds) of the next attempt, or -1. */
	UFUNCTION(BlueprintPure, Category = "Ship|Incidents")
	double GetNextAttemptTime() const;

	//~ ISaveable (record "IncidentDirector")
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void ScheduleNext();
	void ScheduleIn(double GameSeconds);
	void CancelNext();
	void HandleAttempt();

	TSet<FName> PauseReasons;
	int32 ScheduledHandle = 0;
	/** Game seconds the next problem has been held back so far. */
	double HeldSeconds = 0.0;
	FWorldSaveable SaveEntry;
};
