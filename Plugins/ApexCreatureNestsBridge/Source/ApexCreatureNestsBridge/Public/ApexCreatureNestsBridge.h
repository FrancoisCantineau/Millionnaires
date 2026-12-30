#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureNestsBridge.generated.h"

class UApexCreatureSubsystem;
class UCreatureNestSubsystem;
enum class EApexPhase : uint8;

/**
 * Apex creature -> creature nests: its light burns them. Entering a zone it hurts every nest there
 * (Nest.Damage.Light, ArrivalDamage), and they hardly grow while it stays (GrowthMultiplier). A visit
 * is a disaster that cleans: letting it come through an infested zone can be a choice.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureNestsBridge.ApexCreatureNestsBridge].
 */
UCLASS(Config = Game)
class APEXCREATURENESTSBRIDGE_API UApexCreatureNestsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(Config)
	float ArrivalDamage = 60.f;

	UPROPERTY(Config)
	float GrowthMultiplier = 0.25f;

private:
	void HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource);
	void HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase);
	void Refresh(bool bBurn);

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UCreatureNestSubsystem> Nests;
	FDelegateHandle MovedHandle;
	FDelegateHandle PhaseHandle;
	FGameplayTag Slowed;
};
