#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CreatureNestsZoneBridge.generated.h"

class UCreatureNestSubsystem;
class UZoneResourceSubsystem;
struct FCreatureNestState;

/** "Nests eat this": one line of the bridge's config. */
USTRUCT()
struct CREATURENESTSZONEBRIDGE_API FCreatureNestDrainRule
{
	GENERATED_BODY()

	/** Resource taken from the infested zone (Resource.*; a parent takes from its children too). */
	UPROPERTY()
	FGameplayTag Resource;

	/** Units taken per game day for each point of pressure (a mature nest = 1). */
	UPROPERTY()
	float PerPressurePerDay = 1.f;
};

/**
 * Nests -> zones (one stock shared by the Dispatch and the player's loot):
 *  - each infested zone gets a danger modifier "CreatureNests" = pressure x DangerPerPressure
 *    (capped), so crews sent there come back worse and the zone looks dangerous on screens;
 *  - every game hour, mature and growing nests eat their zone's stocks (DrainRules), so food in
 *    an infested cold room runs out and the crew must go further;
 *  - nest sites placed without a zone take the zone of the Zone Volume they stand in.
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsZoneBridge.CreatureNestsZoneBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSZONEBRIDGE_API UCreatureNestsZoneBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Danger (0..1 scale of zones) added per point of pressure. */
	UPROPERTY(Config)
	float DangerPerPressure = 0.12f;

	UPROPERTY(Config)
	float MaxDanger = 0.4f;

	/** What nests eat. Empty = nothing. */
	UPROPERTY(Config)
	TArray<FCreatureNestDrainRule> DrainRules;

	/** Only known nests raise the danger (unknown ones still eat). */
	UPROPERTY(Config)
	bool bDangerFromKnownNestsOnly = false;

private:
	void HandleNestChanged(const FCreatureNestState& Nest, const FGameplayTag& EventTag);

	UFUNCTION()
	void HandleHourChanged(int32 NewHour, int32 Day);

	void RefreshDanger();

	TWeakObjectPtr<UCreatureNestSubsystem> BoundNests;
	TWeakObjectPtr<UZoneResourceSubsystem> BoundZones;
	FDelegateHandle NestHandle;
	FDelegateHandle RestoredHandle;
	TSet<FGameplayTag> DangerZones;
	bool bClockBound = false;
};
