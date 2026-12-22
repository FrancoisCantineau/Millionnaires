#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureZoneBridge.generated.h"

class UApexCreatureSubsystem;
class UZoneResourceSubsystem;
enum class EApexPhase : uint8;

/**
 * Zones <-> apex creature:
 *  - the Zone Volumes tell it where the player is, the zone definitions give the names it is
 *    announced with;
 *  - the zone it is in gets a danger modifier ("ApexCreature"): crews sent there risk more.
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureZoneBridge.ApexCreatureZoneBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREZONEBRIDGE_API UApexCreatureZoneBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Danger (0..1 scale of zones) added where it is. */
	UPROPERTY(Config)
	float Danger = 0.35f;

private:
	void HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource);
	void HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase);
	void Refresh();

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UZoneResourceSubsystem> Zones;
	FDelegateHandle MovedHandle;
	FDelegateHandle PhaseHandle;
	FGameplayTag Shown;
};
