#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "CreatureNestsCreatureBridge.generated.h"

class ACreatureNestActor;
class APawn;
class UCreatureNestSubsystem;
struct FCreatureNestState;
struct FCreatureNestHit;

/**
 * Nests <-> creatures:
 *  - a creature coming out of a nest lives in the Creature Territory Volume around its nest
 *    (when its Creature component has no territory yet), so it roams and ambushes near it;
 *  - when a nest is hurt (and when it dies), the creatures within AlertRadius hear it scream and
 *    come (a loud noise at the nest);
 *  - the nests of the territories the player stands in raise the threat director's aggression
 *    (key "CreatureNests"), so an infested area is more aggressive than a clean one.
 * Tuning in DefaultGame.ini, section [/Script/CreatureNestsCreatureBridge.CreatureNestsCreatureBridge].
 */
UCLASS(Config = Game)
class CREATURENESTSCREATUREBRIDGE_API UCreatureNestsCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Creatures within this distance (cm) of a hurt nest rush to it. */
	UPROPERTY(Config)
	float AlertRadius = 3500.f;

	/** Loudness of the scream (the creature hearing scale, 1 = a normal noise). */
	UPROPERTY(Config)
	float AlertLoudness = 2.f;

	/** Aggression added per point of nest pressure in the player's territories. */
	UPROPERTY(Config)
	float AggressionPerPressure = 0.1f;

	UPROPERTY(Config)
	float MaxAggressionBoost = 0.3f;

private:
	void HandleSpawning(ACreatureNestActor* Nest, APawn* Creature);
	void HandleHurt(const FCreatureNestState& Nest, const FCreatureNestHit& Hit);
	void Alert(const FVector& Location);
	void RefreshAggression();

	TWeakObjectPtr<UCreatureNestSubsystem> BoundNests;
	FDelegateHandle SpawningHandle;
	FDelegateHandle HurtHandle;
	FTimerHandle RefreshTimer;
	double LastAlertTime = -1000.0;
};
