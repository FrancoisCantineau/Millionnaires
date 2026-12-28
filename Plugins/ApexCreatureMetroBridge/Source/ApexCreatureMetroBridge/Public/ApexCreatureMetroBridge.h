#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureMetroBridge.generated.h"

class UApexCreatureSubsystem;
class UMetroNetworkSubsystem;

/**
 * Metro <-> apex creature: the third rail carries it. The zones of two stations joined by an open
 * track are linked for its travels, so reopening the metro also opens the ship to it. When it takes
 * that way, the stations at both ends announce an unexplained surge: the player hears it coming.
 * Text: ApexCreatureMetro.Surge ({From}, {To}; Project Settings > Game Texts).
 */
UCLASS()
class APEXCREATUREMETROBRIDGE_API UApexCreatureMetroBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleNetworkChanged();

	void HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource);

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UMetroNetworkSubsystem> Metro;
	FDelegateHandle MovedHandle;
};
