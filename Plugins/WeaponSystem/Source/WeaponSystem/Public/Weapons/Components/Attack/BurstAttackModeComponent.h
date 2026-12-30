// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Header
 * Notes: Attack mode implementation, focused on burst attack
 */

#pragma once

#include "CoreMinimal.h"
#include "Weapons/Components/Attack/AttackModeComponentBase.h"
#include "BurstAttackModeComponent.generated.h"

/** Attack mode that fires a burst of shots per trigger press. */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UBurstAttackModeComponent : public UAttackModeComponentBase
{
	GENERATED_BODY()

public :
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Burst")
	int32 ShotsPerBurst = 3;

	// Delay between shots in the burst
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Burst")
	float TimeBetweenBurstShots = 0.1f;
	
	
	virtual void StopAttacking() override;

	virtual void AbortAttacking() override;

	
	virtual void Attack() override;

	void PerformBurstShot();

protected :

	int ShotsFired = 0;
	
	FTimerHandle BurstTimerHandle;
};
