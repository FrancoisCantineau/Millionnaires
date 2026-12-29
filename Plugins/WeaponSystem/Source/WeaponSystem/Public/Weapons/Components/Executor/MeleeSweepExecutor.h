#pragma once

#include "CoreMinimal.h"
#include "Weapons/Components/Executor/AttackExecutorBase.h"
#include "MeleeSweepExecutor.generated.h"

/**
 * Melee without animation nor hit box: a sphere swept from the shooter's eyes, as far as the attack range.
 * Hits the first pawns in reach (not through walls); when there is none, whatever solid stands in front
 * (a nest, growth, a breakable prop). Needs an attack with an aim (data weapons), else uses the muzzle.
 */
UCLASS(meta = (DisplayName = "Melee Sweep"))
class WEAPONSYSTEM_API UMeleeSweepExecutor : public UAttackExecutorBase
{
	GENERATED_BODY()

public:
	/** Half width of the swing (cm). */
	UPROPERTY(EditAnywhere, Category = "Melee", meta = (ClampMin = "1"))
	float SweepRadius = 25.f;

	/** Pawns one swing can hit. */
	UPROPERTY(EditAnywhere, Category = "Melee", meta = (ClampMin = "1"))
	int32 MaxTargets = 1;

	virtual void ExecuteAttack(FWeaponContextStruct ContextStruct) override;

private:
	bool IsReachable(const UWorld& World, const FVector& Start, const FHitResult& Hit) const;
};
