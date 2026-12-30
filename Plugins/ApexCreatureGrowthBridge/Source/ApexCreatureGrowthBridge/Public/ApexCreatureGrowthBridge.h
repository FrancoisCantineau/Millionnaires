#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureGrowthBridge.generated.h"

class UApexCreatureSubsystem;
class UOrganicGrowthSubsystem;

/**
 * Apex creature -> organic growth: where it fed, the growth dries up a little (ScorchAmount) and
 * stops for a while (ScorchHours). Too little to replace the torch.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureGrowthBridge.ApexCreatureGrowthBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREGROWTHBRIDGE_API UApexCreatureGrowthBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(Config)
	float ScorchAmount = 0.05f;

	/** Game hours without growth. */
	UPROPERTY(Config)
	float ScorchHours = 1.f;

private:
	void HandleZoneDrained(const FGameplayTag& Zone);

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UOrganicGrowthSubsystem> Growth;
	FDelegateHandle DrainedHandle;
};
