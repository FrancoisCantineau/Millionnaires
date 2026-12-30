#include "Weapons/Components/Executor/MeleeSweepExecutor.h"

#include "Weapons/WeaponBase.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace MeleeSweepPrivate
{
	/** Where the blow lands: the sweep gives no impact point for what it already touches at the start. */
	FVector GetImpactPoint(const FHitResult& Hit, const FVector& Start)
	{
		if (!Hit.bStartPenetrating)
		{
			return Hit.ImpactPoint;
		}
		const AActor* Actor = Hit.GetActor();
		return Actor && Actor->IsA<APawn>() ? Actor->GetActorLocation() : Start;
	}
}

void UMeleeSweepExecutor::ExecuteAttack(FWeaponContextStruct ContextStruct)
{
	Super::ExecuteAttack(ContextStruct);

	UWorld* World = GetWorld();
	const USkeletalMeshComponent* Mesh = OwnerWeapon ? OwnerWeapon->GetWeaponMesh() : nullptr;
	if (!World || !Mesh)
	{
		return;
	}
	const FVector Start = ContextStruct.bUseAim ? ContextStruct.AimStart : Mesh->GetSocketLocation(MuzzleSocketName);
	const FVector Forward = ContextStruct.bUseAim ? ContextStruct.AimDirection.GetSafeNormal() : Mesh->GetSocketRotation(MuzzleSocketName).Vector();
	const FVector End = Start + Forward * FMath::Max(ContextStruct.Range - SweepRadius, 1.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponMeleeSweep), false);
	Params.AddIgnoredActor(OwnerWeapon.Get());
	Params.AddIgnoredActor(OwnerWeapon->GetOwner());
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(SweepRadius), Params);

	TArray<FHitResult> Targets;
	const FHitResult* Obstacle = nullptr;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!IsSolidHit(Hit))
		{
			continue;
		}
		if (!HitActor->IsA<APawn>())
		{
			// The floor under the feet or the wall alongside, brushed by the sphere, is not a target.
			const FVector ToImpact = (Hit.ImpactPoint - Start).GetSafeNormal();
			if (!Obstacle && !Hit.bStartPenetrating && FVector::DotProduct(ToImpact, Forward) > 0.7f)
			{
				Obstacle = &Hit;
			}
			continue;
		}
		const bool bKnown = Targets.ContainsByPredicate([HitActor](const FHitResult& Other) { return Other.GetActor() == HitActor; });
		if (!bKnown && Targets.Num() < MaxTargets && IsReachable(*World, Start, Hit))
		{
			Targets.Add(Hit);
		}
	}
	if (Targets.IsEmpty() && Obstacle)
	{
		Targets.Add(*Obstacle);
	}
	for (const FHitResult& Hit : Targets)
	{
		if (AActor* HitActor = Hit.GetActor())
		{
			OnHit(Hit, MeleeSweepPrivate::GetImpactPoint(Hit, Start), HitActor);
		}
	}
	EndAttackExecution();
}

bool UMeleeSweepExecutor::IsReachable(const UWorld& World, const FVector& Start, const FHitResult& Hit) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponMeleeReach), false);
	Params.AddIgnoredActor(OwnerWeapon.Get());
	Params.AddIgnoredActor(OwnerWeapon->GetOwner());
	Params.AddIgnoredActor(Hit.GetActor());
	FHitResult Blocker;
	return !World.LineTraceSingleByChannel(Blocker, Start, MeleeSweepPrivate::GetImpactPoint(Hit, Start), ECC_Visibility, Params);
}
