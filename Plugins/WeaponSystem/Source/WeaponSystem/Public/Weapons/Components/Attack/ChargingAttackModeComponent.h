// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Header
 * Notes: Attack mode implementation, focused on charging attack
 */

#pragma once

#include "CoreMinimal.h"
#include "Weapons/Components/Attack/AttackModeComponentBase.h"
#include "ChargingAttackModeComponent.generated.h"

/** Attack mode that charges while held and fires on release, stronger the longer it was charged. */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UChargingAttackModeComponent : public UAttackModeComponentBase
{
	GENERATED_BODY()

public :

	//** Functions */
	
	virtual void StartAttacking() override;
	virtual void StopAttacking() override;
	virtual void AbortAttacking() override { bIsCharging = false; Super::AbortAttacking(); }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	//** Properties */

	UPROPERTY(EditAnywhere)
	float MaxChargeTime = 2.f;

	/** Share of the damage of an attack released at once. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.01", ClampMax = "1"))
	float MinChargeDamage = 0.2f;

	/** 0 to 1, while the trigger is held. */
	float GetChargeRatio() const { return bIsCharging ? CurrentChargeRatio : 0.f; }

protected:
	
	float CurrentChargeRatio = 0.f;
	
	bool bIsCharging = false;
	
	float ChargeStartTime = 0.f;
};
