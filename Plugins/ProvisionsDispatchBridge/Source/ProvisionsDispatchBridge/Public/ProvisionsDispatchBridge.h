#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ProvisionsTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProvisionsDispatchBridge.generated.h"

class UDispatchSubsystem;
class UProvisionsSubsystem;

/** Project Settings > Game > Provisions: Dispatch. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Provisions: Dispatch"))
class PROVISIONSDISPATCHBRIDGE_API UProvisionsDispatchSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Where the stores of the crew are: cold only while that cold zone has power. Empty = never cold. */
	UPROPERTY(Config, EditAnywhere, Category = "Stores")
	FGameplayTag StoreZone;

	/** Food that lifts the spirits when some is left after a full meal. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale")
	FGameplayTag TreatResource;

	/** Stress lost by each member that day. */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TreatStressRelief = 0.04f;

	/** Stress gained a day by each member of a completely starved crew (scaled by the hunger). */
	UPROPERTY(Config, EditAnywhere, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StressPerDayStarved = 0.25f;

	/** Success chance lost on every mission by a completely starved crew (scaled by the hunger). */
	UPROPERTY(Config, EditAnywhere, Category = "Work", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SuccessLossStarved = 0.2f;
};

/**
 * PROJECT GLUE between Provisions and Dispatch: the portions change what the crew uses each day, the food
 * of the stores goes bad (and becomes compost), short days make the crew hungry, and a hungry crew is
 * afraid and fails more. Fresh food left after a full meal calms everyone a little.
 * Lines: game texts ProvisionsDispatch.Term (success chance), ProvisionsDispatch.Log.Spoiled ({0} units).
 * Disable this plugin: the crew eats one ration a day, food keeps for ever.
 */
UCLASS()
class PROVISIONSDISPATCHBRIDGE_API UProvisionsDispatchBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleRationsChanged(ERationLevel NewLevel);

	UFUNCTION()
	void HandleHungerChanged(float Hunger01, ECrewHungerStage Stage);

	UFUNCTION()
	void HandleRestored();

	UFUNCTION()
	void HandleUpkeep(FGameplayTag Resource, float FullNeed, float Got);

	void HandleSpoilStep(float Days);
	void RefreshModifiers();

	TWeakObjectPtr<UProvisionsSubsystem> Provisions;
	TWeakObjectPtr<UDispatchSubsystem> BoundDispatch;
	FDelegateHandle SpoilHandle;
	/** Units lost since the last line on the log. */
	float SpoiledSinceLog = 0.f;
};
