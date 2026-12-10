#include "ZeroGravityRecoilComponent.h"

#include "ZeroGravityMovementComponent.h"

#include "GameFramework/Pawn.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/WeaponBase.h"

UZeroGravityRecoilComponent::UZeroGravityRecoilComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UZeroGravityRecoilComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner()))
	{
		Weapon->OnAttackPerformed.AddUniqueDynamic(this, &UZeroGravityRecoilComponent::HandleAttackPerformed);
	}
}

void UZeroGravityRecoilComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner()))
	{
		Weapon->OnAttackPerformed.RemoveDynamic(this, &UZeroGravityRecoilComponent::HandleAttackPerformed);
	}
	Super::EndPlay(EndPlayReason);
}

float UZeroGravityRecoilComponent::GetRecoilSpeed() const
{
	if (RecoilSpeed >= 0.0f)
	{
		return RecoilSpeed;
	}
	const float MinRecoil = static_cast<float>(AutoRecoilRange.X);
	const float MaxRecoil = FMath::Max(MinRecoil, static_cast<float>(AutoRecoilRange.Y));
	const AWeaponBase* Weapon = Cast<AWeaponBase>(GetOwner());
	const UWeaponData* Data = Weapon ? Weapon->WeaponData.Get() : nullptr;
	if (!Data)
	{
		return MinRecoil;
	}
	const float Damage = Data->BaseDamage * static_cast<float>(FMath::Max(1, Data->ProjectilesPerShot));
	return FMath::Clamp(Damage * SpeedPerDamage, MinRecoil, MaxRecoil);
}

APawn* UZeroGravityRecoilComponent::FindHolder() const
{
	for (AActor* Actor = GetOwner() ? GetOwner()->GetOwner() : nullptr; Actor; Actor = Actor->GetOwner())
	{
		if (APawn* Pawn = Cast<APawn>(Actor))
		{
			return Pawn;
		}
	}
	// A weapon attached without an owner: its parent actor.
	AActor* Parent = GetOwner() ? GetOwner()->GetAttachParentActor() : nullptr;
	return Cast<APawn>(Parent);
}

void UZeroGravityRecoilComponent::HandleAttackPerformed()
{
	APawn* Holder = FindHolder();
	UZeroGravityMovementComponent* Body = Holder ? Holder->FindComponentByClass<UZeroGravityMovementComponent>() : nullptr;
	if (!Body || !Body->IsFloating())
	{
		return;
	}
	const FVector Aim = Holder->GetBaseAimRotation().Vector();
	Body->AddFloatingVelocity(-Aim * GetRecoilSpeed());
}
