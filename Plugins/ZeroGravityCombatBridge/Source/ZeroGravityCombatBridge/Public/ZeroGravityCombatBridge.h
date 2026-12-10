#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZeroGravityCombatBridge.generated.h"

struct FEventContext;

/**
 * PROJECT GLUE between ZeroGravity and CombatCore: every Event.Gravity.Impact (a body slamming into
 * a wall while floating, or landing hard when gravity comes back) costs health:
 *   damage = DamageAtThreshold + (impact speed - ThresholdSpeed) x DamagePerSpeed, at most MaxDamage.
 * The impact threshold itself is on each Zero Gravity Movement component (HardImpactSpeed).
 * Tune in DefaultGame.ini, section [/Script/ZeroGravityCombatBridge.ZeroGravityCombatBridge].
 * Disable this plugin and impacts are only felt (sound, camera), never hurt.
 */
UCLASS(Config = Game)
class ZEROGRAVITYCOMBATBRIDGE_API UZeroGravityCombatBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Impact speed the damage formula starts from (cm/s): the default HardImpactSpeed. */
	UPROPERTY(Config)
	float ThresholdSpeed = 700.0f;

	UPROPERTY(Config)
	float DamageAtThreshold = 8.0f;

	/** Extra damage per cm/s above ThresholdSpeed. */
	UPROPERTY(Config)
	float DamagePerSpeed = 0.06f;

	UPROPERTY(Config)
	float MaxDamage = 45.0f;

	/** Health lost for an impact at Speed (cm/s). */
	float GetDamageForSpeed(float Speed) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleImpact(const FEventContext& Context);

	FDelegateHandle ImpactHandle;
};
