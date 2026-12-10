// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "WeaponBase" Header
 * Notes: Attack mode implementation, focused on instant attack
 */

#pragma once

#include "CoreMinimal.h"
#include "Weapons/Components/Attack/AttackModeComponentBase.h"
#include "InstantAttackModeComponent.generated.h"

/** Attack mode that fires once per trigger press, or continuously in full auto. */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UInstantAttackModeComponent : public UAttackModeComponentBase
{
	GENERATED_BODY()

public:
	
	virtual void Attack() override;
};
