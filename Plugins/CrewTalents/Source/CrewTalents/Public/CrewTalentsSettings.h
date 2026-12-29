#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CrewTalentsSettings.generated.h"

class UCrewTalentBook;

/** Project Settings > Game > Crew Talents. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Crew Talents"))
class CREWTALENTS_API UCrewTalentsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Who is who. Without it everybody is the same. */
	UPROPERTY(Config, EditAnywhere, Category = "Talents")
	TSoftObjectPtr<UCrewTalentBook> Book;

	/** Experience to go from a level to the next. */
	UPROPERTY(Config, EditAnywhere, Category = "Experience", meta = (ClampMin = "0.1"))
	float ExperiencePerLevel = 8.f;

	UPROPERTY(Config, EditAnywhere, Category = "Experience", meta = (ClampMin = "1"))
	int32 MaxLevel = 5;

	/** Each level above the first makes jobs and talents that much stronger (0.1 = 10 %). */
	UPROPERTY(Config, EditAnywhere, Category = "Experience", meta = (ClampMin = "0.0"))
	float TalentGainPerLevel = 0.1f;

	/** Each level above the first takes that much off the flaws and fears. */
	UPROPERTY(Config, EditAnywhere, Category = "Experience", meta = (ClampMin = "0.0", ClampMax = "0.25"))
	float FlawReliefPerLevel = 0.1f;

	/** Chance given to a team by two members who would die for each other (taken, if they hate each other). */
	UPROPERTY(Config, EditAnywhere, Category = "Bonds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BondChance01 = 0.08f;

	/** Bonds weaker than this change nothing and are not shown. */
	UPROPERTY(Config, EditAnywhere, Category = "Bonds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BondFrom = 0.15f;

	/** An exhausted member works, aims and reloads that much worse (scaled by the fatigue). */
	UPROPERTY(Config, EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float FatigueLoss01 = 0.2f;

	/** The same for a terrified one. */
	UPROPERTY(Config, EditAnywhere, Category = "Condition", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float StressLoss01 = 0.15f;
};
