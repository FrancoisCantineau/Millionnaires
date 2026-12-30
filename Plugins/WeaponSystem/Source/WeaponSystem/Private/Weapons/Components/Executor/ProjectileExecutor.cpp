// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Source
 * Notes: Implements the logic for attack execution, this one is used for projectile attacks.
 */

#include "Weapons/Components/Executor/ProjectileExecutor.h"
#include "Weapons/WeaponBase.h"
#include "WeaponSystemModule.h"

#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Weapons/Components/Executor/AttackExecutorBase.h"

void UProjectileExecutor::ExecuteAttack(FWeaponContextStruct ContextStruct)
{
	if (!OwnerWeapon || !ProjectileClass)
	{
		UE_LOG(LogWeaponSystem, Warning, TEXT("ProjectileExecutor: Missing weapon or projectile class"));
		return;
	}
	
	Super::ExecuteAttack(ContextStruct);

	USkeletalMeshComponent* Mesh = OwnerWeapon->GetWeaponMesh();
	FVector SpawnLocation = Mesh->GetSocketLocation(MuzzleSocketName);
	FRotator MuzzleRotation = Mesh->GetSocketRotation(MuzzleSocketName);
	if (ContextStruct.bUseAim)
	{
		// In front of the eyes, a little below: it flies where the shooter looks.
		MuzzleRotation = ContextStruct.AimDirection.Rotation();
		SpawnLocation = ContextStruct.AimStart + ContextStruct.AimDirection.GetSafeNormal() * 60.f - FVector(0.f, 0.f, 10.f);
	}
	
	int32 Num = FMath::Max(ContextStruct.ProjectileCount, 1);
	float TotalSpread = ContextStruct.SpreadAngle;
	float HalfSpread = TotalSpread / 2.f;
	
	for (int32 i = 0; i < ContextStruct.ProjectileCount; i++)
	{
		float LerpAlpha = (Num == 1) ? 0.5f : float(i) / float(Num - 1);
		float YawOffset = FMath::Lerp(-HalfSpread, HalfSpread, LerpAlpha);

		FRotator SpawnRotation = MuzzleRotation;
		SpawnRotation.Yaw += YawOffset;

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = OwnerWeapon.Get();
		SpawnParams.Instigator = ContextStruct.Instigator;

		AProjectileBase* Projectile = OwnerWeapon->GetWorld()->SpawnActor<AProjectileBase>(
			ProjectileClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams
		);
		if (Projectile)
		{
			Projectile->InitializeProjectile(CurrentDamageData);
		}
	}
	EndAttackExecution();
}
