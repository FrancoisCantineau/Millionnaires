#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TraversalMovesCombatBridge.generated.h"

struct FEventContext;

/**
 * PROJECT GLUE between TraversalMoves and CombatCore: falls hurt. Every Event.Traversal.HardLanding
 * (landing speed already softened by a roll) costs
 *   damage = DamageAtThreshold + (speed - ThresholdSpeed) x DamagePerSpeed, at most MaxDamage.
 * The hard landing threshold itself is on each Traversal Moves component (HardLandingSpeed).
 * Tune in DefaultGame.ini, section [/Script/TraversalMovesCombatBridge.TraversalMovesCombatBridge].
 * Disable this plugin and falls are only heard, never felt.
 */
UCLASS(Config = Game)
class TRAVERSALMOVESCOMBATBRIDGE_API UTraversalMovesCombatBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Landing speed the damage formula starts from (cm/s): the default HardLandingSpeed. */
	UPROPERTY(Config)
	float ThresholdSpeed = 900.0f;

	UPROPERTY(Config)
	float DamageAtThreshold = 10.0f;

	/** Extra damage per cm/s above ThresholdSpeed. */
	UPROPERTY(Config)
	float DamagePerSpeed = 0.08f;

	UPROPERTY(Config)
	float MaxDamage = 80.0f;

	/** Health lost for a landing at Speed (cm/s). */
	float GetDamageForSpeed(float Speed) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleHardLanding(const FEventContext& Context);

	FDelegateHandle LandingHandle;
};
