#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "DispatchMissionSettings.generated.h"

class UDispatchMissionDefinition;

/** "This team mission and the missions of this kind of incident fix the same thing" (in the same zone). */
USTRUCT()
struct DISPATCHMISSIONBRIDGE_API FDispatchSameProblem
{
	GENERATED_BODY()

	/** What a team is sent on. */
	UPROPERTY(EditAnywhere, Category = "Problem")
	TSoftObjectPtr<UDispatchMissionDefinition> TeamMission;

	/** Linked Incident Tag of the player's missions (child tags too). */
	UPROPERTY(EditAnywhere, Category = "Problem", meta = (Categories = "Incident"))
	FGameplayTag IncidentTag;
};

/** Project Settings > Game > Dispatch and Missions. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dispatch and Missions"))
class DISPATCHMISSIONBRIDGE_API UDispatchMissionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Which team missions and player missions are the same problem. */
	UPROPERTY(Config, EditAnywhere, Category = "Same Problem")
	TArray<FDispatchSameProblem> SameProblems;

	/** A team is sent before the player left: the player's mission goes back on the board. */
	UPROPERTY(Config, EditAnywhere, Category = "Same Problem")
	bool bSetAsideWhenTeamSent = true;

	/** The team came back without fixing it: the mission is the player's again, if they have no other. */
	UPROPERTY(Config, EditAnywhere, Category = "Same Problem")
	bool bGiveBackWhenTeamFails = true;

	/** The player can fetch supplies in person (needs an inventory plugged in the Dispatch). */
	UPROPERTY(Config, EditAnywhere, Category = "In Person")
	bool bCanFetchSupplies = true;

	/** The player can scout an unknown zone in person. */
	UPROPERTY(Config, EditAnywhere, Category = "In Person")
	bool bCanScout = true;

	/** Units to bring back at most (less if the zone has less). */
	UPROPERTY(Config, EditAnywhere, Category = "In Person", meta = (ClampMin = "1"))
	int32 UnitsToBringBack = 4;
};
