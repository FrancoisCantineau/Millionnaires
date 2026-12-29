#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "CrewRescueSubsystem.generated.h"

class AActor;
class USoundBase;

DECLARE_MULTICAST_DELEGATE_FourParams(FOnAnyCrewRescueLine, const FText& /*Speaker*/, const FText& /*Text*/, USoundBase* /*Voice*/, const AActor* /*Where*/);

USTRUCT()
struct CREWRESCUE_API FCrewRescueSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> Recruited;

	/** Hired and announced to the crew (Event.Crew.Arrived). Hired only: still on the way back. */
	UPROPERTY()
	TArray<FName> Arrived;

	UPROPERTY()
	TArray<FName> Found;

	/** Gone for this run (calls left unanswered). */
	UPROPERTY()
	TArray<FName> Taken;

	/** CrewId -> rescue site id, so a run keeps its layout across reloads. */
	UPROPERTY()
	TMap<FName, FName> SiteAssignments;

	/** Rescue site id -> container id holding its key. */
	UPROPERTY()
	TMap<FName, FName> KeyPlacements;
};

/** Who was found and hired, and where this run placed them. Saved (global record "CrewRescue"). */
UCLASS()
class CREWRESCUE_API UCrewRescueSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Crew")
	bool IsRecruited(FName CrewId) const { return Data.Recruited.Contains(CrewId); }

	UFUNCTION(BlueprintPure, Category = "Crew")
	bool IsFound(FName CrewId) const { return Data.Found.Contains(CrewId); }

	UFUNCTION(BlueprintPure, Category = "Crew")
	TArray<FName> GetRecruitedCrew() const { return Data.Recruited; }

	void MarkRecruited(FName CrewId) { if (!CrewId.IsNone()) { Data.Recruited.AddUnique(CrewId); } }
	/** True the first time only: whoever gets it publishes Event.Crew.Arrived. */
	bool MarkArrived(FName CrewId)
	{
		if (CrewId.IsNone() || Data.Arrived.Contains(CrewId))
		{
			return false;
		}
		Data.Arrived.Add(CrewId);
		return true;
	}
	void MarkFound(FName CrewId) { if (!CrewId.IsNone()) { Data.Found.AddUnique(CrewId); } }

	UFUNCTION(BlueprintPure, Category = "Crew")
	bool IsTaken(FName CrewId) const { return Data.Taken.Contains(CrewId); }

	void MarkTaken(FName CrewId) { if (!CrewId.IsNone()) { Data.Taken.AddUnique(CrewId); } }

	FName GetAssignedSite(FName CrewId) const;
	void AssignSite(FName CrewId, FName SiteId) { Data.SiteAssignments.Add(CrewId, SiteId); }

	FName GetKeyContainer(FName SiteId) const;
	void SetKeyContainer(FName SiteId, FName ContainerId) { Data.KeyPlacements.Add(SiteId, ContainerId); }

	/** New run: forgets placements and who was taken (recruited crew stay recruited unless bAlsoRecruited). */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void ResetRun(bool bAlsoRecruited = false);

	/** A save was loaded: a save comes back into a level that already runs, whoever stands in it is out of date. */
	FSimpleMulticastDelegate OnRestored;

	/** Every line said, whoever says it (a subtitle bridge). Bound = no debug text. */
	FOnAnyCrewRescueLine OnAnyLineSpoken;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FCrewRescueSaveData Data;
};
