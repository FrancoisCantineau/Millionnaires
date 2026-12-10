// Fill out your copyright notice in the Description page of Project Settings.


/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Header
 * Notes: Implements the logic for disapearing attack effects.
 */

#pragma once

#include "CoreMinimal.h"
#include "Weapons/Components/Effect/WeaponEffectBaseComponent.h"
#include "DisapearEffectComponent.generated.h"

/** Weapon hit effect that destroys the actor that was hit (debug / special weapons). */
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class WEAPONSYSTEM_API UDisapearEffectComponent : public UWeaponEffectBaseComponent
{
	GENERATED_BODY()
	
	virtual void ApplyEffect(const FHitResult& Hit, AActor* Instigator) override;
};
