// Fill out your copyright notice in the Description page of Project Settings.

/* 
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Last Updated by: "Francois"
 * Class: "AttackModeComponentBase" Source
 * Notes: Implements the logic for attack execution, this one is used for line trace attacks.
 */


#include "Weapons/Components/Executor/LineTraceExecutor.h"
#include "Weapons/WeaponBase.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Weapons/Components/Executor/AttackExecutorBase.h"


void ULineTraceExecutor::Initialize(AWeaponBase* Weapon)
{
	Super::Initialize(Weapon);

	if (!OwnerWeapon) return;
	
	USkeletalMeshComponent* Mesh = OwnerWeapon->GetWeaponMesh();
	
	if (LaserBeamVFX && Mesh)
	{
		TraceParticle = UNiagaraFunctionLibrary::SpawnSystemAttached(
			LaserBeamVFX,          
			Mesh,                  
			FName("Muzzle"),        
			FVector::ZeroVector,   
			FRotator::ZeroRotator,  
			EAttachLocation::SnapToTarget,
			false                   
		);

		if (TraceParticle)
		{
			TraceParticle->Deactivate();
		}
	}
}

void ULineTraceExecutor::ExecuteAttack(FWeaponContextStruct ContextStruct)
{
	Super::ExecuteAttack(ContextStruct);
	
	if (!OwnerWeapon || !OwnerWeapon->WeaponData)
		return;

	const USkeletalMeshComponent* Mesh = OwnerWeapon->GetWeaponMesh();
	UWorld* World = OwnerWeapon->GetWorld();
	if (!Mesh || !World)
	{
		return;
	}

	const FVector Start = ContextStruct.bUseAim ? ContextStruct.AimStart : Mesh->GetSocketLocation("Muzzle");
	const FVector Forward = ContextStruct.bUseAim ? ContextStruct.AimDirection.GetSafeNormal() : Mesh->GetSocketRotation("Muzzle").Vector();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponLineTrace), false);
	Params.AddIgnoredActor(OwnerWeapon.Get());
	Params.AddIgnoredActor(OwnerWeapon->GetOwner());

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	if (ContextStruct.bUseAim)
	{
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	}

	// Pellets on the same target make one hit, as strong as all of them.
	struct FPelletHit
	{
		FHitResult Hit;
		int32 Count = 0;
	};
	TArray<FPelletHit> PelletHits;
	FVector TraceEndPoint = Start + Forward * ContextStruct.Range;

	const int32 Pellets = FMath::Max(ContextStruct.ProjectileCount, 1);
	const float HalfAngle = FMath::DegreesToRadians(FMath::Max(ContextStruct.SpreadAngle, 0.f) * 0.5f);
	for (int32 Pellet = 0; Pellet < Pellets; ++Pellet)
	{
		const FVector Direction = HalfAngle > 0.f ? FMath::VRandCone(Forward, HalfAngle) : Forward;
		const FVector End = Start + Direction * ContextStruct.Range;
		TArray<FHitResult> Hits;
		World->LineTraceMultiByObjectType(Hits, Start, End, ObjectParams, Params);

		int32 PawnsLeft = FMath::Max(ContextStruct.Penetration, 0) + 1;
		TSet<const AActor*> Crossed; // a character has a capsule and a mesh
		for (const FHitResult& Hit : Hits)
		{
			AActor* HitActor = Hit.GetActor();
			if (!IsSolidHit(Hit) || Crossed.Contains(HitActor))
			{
				continue;
			}
			Crossed.Add(HitActor);
			TraceEndPoint = Hit.ImpactPoint;

			FPelletHit* Known = PelletHits.FindByPredicate([HitActor](const FPelletHit& Other) { return Other.Hit.GetActor() == HitActor; });
			if (!Known)
			{
				Known = &PelletHits.AddDefaulted_GetRef();
				Known->Hit = Hit;
			}
			++Known->Count;

			const bool bPawn = HitActor->IsA<APawn>();
			if (!bPawn || --PawnsLeft <= 0)
			{
				break;
			}
		}
	}

	if (TraceParticle)
	{
		TraceParticle->Activate();
		TraceParticle->SetVariableVec3(FName(*ParticleVariable), TraceEndPoint);
	}

	for (const FPelletHit& Pellet : PelletHits)
	{
		// A target may have died and gone because of the previous one (blast).
		if (AActor* HitActor = Pellet.Hit.GetActor())
		{
			const FGameplayEffectSpecHandle Original = ScaleCurrentDamage(static_cast<float>(Pellet.Count));
			OnHit(Pellet.Hit, Pellet.Hit.ImpactPoint, HitActor);
			CurrentDamageData.DamageSpec = Original;
		}
	}

	EndAttackExecution();
}


void ULineTraceExecutor::OnHit(const FHitResult& Hit, FVector ImpactPoint, AActor* TargetActor)
{
	if (ParticleVariable != "None")
	{
		if (TraceParticle)
		{
			TraceParticle->Activate();
		
			TraceParticle->SetVariableVec3(FName(*ParticleVariable), Hit.ImpactPoint);
		}
		
	}

	Super::OnHit(Hit, Hit.ImpactPoint, Hit.GetActor());
}

void ULineTraceExecutor::EndAttackExecution()
{
	Super::EndAttackExecution();

	if (TraceParticle)
	{
		TraceParticle->Deactivate();
	}
}

