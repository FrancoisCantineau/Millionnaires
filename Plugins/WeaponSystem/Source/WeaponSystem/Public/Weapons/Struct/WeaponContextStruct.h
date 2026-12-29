#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "GameplayEffect.h"
#include "Combat/Damages/Data/DamageData.h"
#include "WeaponContextStruct.generated.h"

USTRUCT(BlueprintType)
struct FWeaponContextStruct
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	APawn* Instigator = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProjectileCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float VerticalSpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayEffectSpecHandle DamageSpec;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damages")
	FDamageData DamageData;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ProjectileSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bStopOnFirstHit = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ExplosionRadius = 0.f;

	// FX
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag ImpactCueTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag ExplosionCueTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<UGameplayEffect>> WeaponEffects;

	/** True = the attack starts at AimStart along AimDirection (the shooter's eyes) instead of the muzzle socket.
	 *  Set by the native fire of data weapons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUseAim = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector AimStart = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector AimDirection = FVector::ForwardVector;

	/** Pawns the attack goes through after the first one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Penetration = 0;
	
};