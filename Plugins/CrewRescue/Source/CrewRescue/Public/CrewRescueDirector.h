#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrewRescueDirector.generated.h"

class ACrewRescueSite;
class UCrewRoster;
class UCrewRescueSubsystem;
struct FCrewRosterEntry;

/**
 * Places this run's lost crewmates (one per level). On first play it picks LostPerRun crewmates
 * from the roster that are not hired yet, gives each a free compatible rescue site, locks the
 * room and hides its key in one of the site's containers (Event.Loot.InjectItem). Everything is
 * remembered (CrewRescue save record), so a reload finds the same people behind the same doors
 * and the key where it was. Placed again when a save is loaded; whoever was hired but still on the way
 * back when the game was saved joins the crew then.
 */
UCLASS(meta = (DisplayName = "Crew Rescue Director"))
class CREWRESCUE_API ACrewRescueDirector : public AActor
{
	GENERATED_BODY()

public:
	ACrewRescueDirector();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	TObjectPtr<UCrewRoster> Roster;

	/** Fixed seed for tests (0 = random). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rescue")
	int32 Seed = 0;

	/** Re-run the placement (debug: after rescue.reset). */
	UFUNCTION(BlueprintCallable, Category = "Rescue")
	void PlaceCrew();

	UFUNCTION(BlueprintPure, Category = "Rescue")
	TArray<APawn*> GetSpawnedCrew() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<APawn>> Spawned;

	FRandomStream Stream;
	FDelegateHandle RestoredHandle;

	UCrewRescueSubsystem* GetCrewSubsystem() const;
	TArray<ACrewRescueSite*> GetSites() const;
	/** Next tick: containers, doors and the Dispatch have their own state by then. */
	void PlaceCrewSoon();
	void FinishArrivals(UCrewRescueSubsystem& Crew);
	void ChooseAssignments(UCrewRescueSubsystem& Crew, const TArray<ACrewRescueSite*>& Sites);
	APawn* SpawnAtSite(const FCrewRosterEntry& Entry, ACrewRescueSite& Site);
	void PlaceKey(UCrewRescueSubsystem& Crew, ACrewRescueSite& Site);
	const FCrewRosterEntry* FindEntry(FName CrewId) const;
};
