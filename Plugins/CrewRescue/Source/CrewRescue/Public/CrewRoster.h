#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CrewRoster.generated.h"

class APawn;

/** One crewmate who may be lost somewhere this run. */
USTRUCT(BlueprintType)
struct CREWRESCUE_API FCrewRosterEntry
{
	GENERATED_BODY()

	/** Stable id (written into the pawn's RecruitableCrewComponent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FName CrewId;

	/** The NPC Blueprint (must have a RecruitableCrewComponent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	TSoftClassPtr<APawn> PawnClass;

	/** Overrides the component's profile when set (e.g. a Dispatch agent profile). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	TSoftObjectPtr<UObject> Profile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Only sites with all these tags (empty = any site). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FGameplayTagContainer RequiredSiteTags;
};

/** The crewmates that can be lost on the ship, and how many per run. */
UCLASS(BlueprintType)
class CREWRESCUE_API UCrewRoster : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	TArray<FCrewRosterEntry> Entries;

	/** Lost crewmates per run, random in [X, Y] (limited by free sites and unrecruited crew). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FIntPoint LostPerRun = FIntPoint(1, 2);
};
