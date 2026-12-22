#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OrganicGrowthTypes.h"
#include "OrganicGrowthPassagesBridge.generated.h"

class UOrganicGrowthSubsystem;
struct FEventContext;

/** Project Settings > Game > Organic Growth: Passages. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Organic Growth: Passages"))
class ORGANICGROWTHPASSAGESBRIDGE_API UOrganicGrowthPassagesSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Bulkheads of a zone at this stage or worse are sealed by the growth. None = never. A bulkhead
	 *  that must stay usable lists other Accepted Reasons than Passage.Seal.Growth. */
	UPROPERTY(Config, EditAnywhere, Category = "Seal")
	EGrowthStage SealStage = EGrowthStage::Consumed;

	/** A breach that opens also opens the passages with the same link tags. */
	UPROPERTY(Config, EditAnywhere, Category = "Breach")
	bool bBreachesOpenPassages = true;
};

/**
 * PROJECT GLUE between OrganicGrowth and Passages.
 *  - Bulkheads of every zone at SealStage or worse are sealed (reason Passage.Seal.Growth): the
 *    growth has welded them. Burning the zone back under the stage unseals them.
 *  - Event.Growth.BreachOpened opens, for good, the passages that carry one of the breach's link
 *    tags (UPassageSubsystem::OpenPassages): the grille behind the eaten panel falls.
 * Seals are recomputed after a load. Disable this plugin and growth and passages ignore each other.
 */
UCLASS()
class ORGANICGROWTHPASSAGESBRIDGE_API UOrganicGrowthPassagesBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Re-reads every zone and gives the seal orders again. */
	void RefreshSeals();

private:
	UFUNCTION()
	void HandleStageChanged(FGameplayTag Area, EGrowthStage NewStage, EGrowthStage OldStage);

	UFUNCTION()
	void HandleGrowthRestored();

	void HandleBreachOpened(const FEventContext& Context);

	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;
	FDelegateHandle BreachHandle;
};
