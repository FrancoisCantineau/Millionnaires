// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/Components/Executor/HitBoxExecutor.h"
#include "Weapons/WeaponBase.h"
#include "Components/BoxComponent.h"

void UHitBoxExecutor::Initialize(AWeaponBase* Weapon)
{
	Super::Initialize(Weapon);

	if (!OwnerWeapon) return;
	
	Hitbox_Main = OwnerWeapon->FindComponentByClass<UBoxComponent>();
	if (!Hitbox_Main)
	{
		return;
	}

	Hitbox_Main->OnComponentBeginOverlap.AddDynamic(this, &UHitBoxExecutor::OnOverlap);
	Hitbox_Main->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hitbox_Main->SetGenerateOverlapEvents(true);
}

void UHitBoxExecutor::ExecuteAttack(FWeaponContextStruct ContextStruct)
{
	Super::ExecuteAttack(ContextStruct);

	if (!Hitbox_Main)
	{
		return;
	}
	AlreadyHitActors.Empty();
	Hitbox_Main->SetGenerateOverlapEvents(true);
	Hitbox_Main->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Hitbox_Main->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}



void UHitBoxExecutor::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor != OwnerWeapon->GetOwner() && OtherActor != OwnerWeapon && !AlreadyHitActors.Contains(OtherActor))
	{
		AlreadyHitActors.Add(OtherActor);

		FVector ImpactPoint = OverlappedComp->GetComponentLocation();

		OnHit(SweepResult, ImpactPoint, OtherActor);
	}
}

void UHitBoxExecutor::EndAttackExecution()
{
	Super::EndAttackExecution();
	if (Hitbox_Main)
	{
		Hitbox_Main->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
