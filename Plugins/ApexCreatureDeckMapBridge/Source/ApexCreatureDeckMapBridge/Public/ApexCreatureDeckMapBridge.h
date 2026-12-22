#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureDeckMapBridge.generated.h"

class UApexCreatureSubsystem;
enum class EApexPhase : uint8;

/**
 * Apex creature -> ship map: the zone it is in shows a power surge (tinted, with a note). The map
 * never says what causes it. Text: ApexCreatureDeckMap.Surge (Project Settings > Game Texts).
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureDeckMapBridge.ApexCreatureDeckMapBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREDECKMAPBRIDGE_API UApexCreatureDeckMapBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Tint of the zone (0..1). */
	UPROPERTY(Config)
	float Danger = 0.6f;

private:
	void HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource);
	void HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase);
	void Refresh();

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	FDelegateHandle MovedHandle;
	FDelegateHandle PhaseHandle;
	FGameplayTag Shown;
};
