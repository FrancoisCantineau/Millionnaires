#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UWeaponsManagerComponent::UWeaponsManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponsManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	OwningCharacter = Cast<ACharacter>(GetOwner());
	if (!OwningCharacter)
	{
		return;
	}

	if (USkeletalMeshComponent* Mesh = OwningCharacter->GetMesh())
	{
		DefaultAnimInstance = Mesh->GetAnimClass();
	}

	if (const UCharacterMovementComponent* Movement = OwningCharacter->GetCharacterMovement())
	{
		DefaultMovement.MaxWalkSpeed = Movement->MaxWalkSpeed;
		DefaultMovement.OrientRotationToMovement = Movement->bOrientRotationToMovement;
		DefaultMovement.UseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
	}
}

AWeaponBase* UWeaponsManagerComponent::SpawnWeapon(TSubclassOf<AWeaponBase> WeaponClass) const
{
	if (!WeaponClass || !OwningCharacter || !GetWorld())
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwningCharacter;
	SpawnParams.Instigator = OwningCharacter;
	return GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, FTransform::Identity, SpawnParams);
}

void UWeaponsManagerComponent::ApplyWeapon(AWeaponBase* Weapon)
{
	if (!Weapon || !OwningCharacter)
	{
		return;
	}

	const UWeaponData* Data = Weapon->WeaponData;
	USkeletalMeshComponent* Mesh = OwningCharacter->GetMesh();

	if (Mesh)
	{
		Weapon->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale, Data ? Data->AttachSocketName : NAME_None);
		if (Data && Data->AnimInstance)
		{
			Mesh->SetAnimInstanceClass(Data->AnimInstance);
		}
	}

	if (Data)
	{
		if (UCharacterMovementComponent* Movement = OwningCharacter->GetCharacterMovement())
		{
			Movement->MaxWalkSpeed = Data->MovementProperties.MaxWalkSpeed;
			Movement->bOrientRotationToMovement = Data->MovementProperties.OrientRotationToMovement;
			Movement->bUseControllerDesiredRotation = Data->MovementProperties.UseControllerDesiredRotation;
		}
	}
}

void UWeaponsManagerComponent::RestoreCharacterDefaults()
{
	if (!OwningCharacter)
	{
		return;
	}

	if (USkeletalMeshComponent* Mesh = OwningCharacter->GetMesh())
	{
		if (DefaultAnimInstance)
		{
			Mesh->SetAnimInstanceClass(DefaultAnimInstance);
		}
	}

	if (UCharacterMovementComponent* Movement = OwningCharacter->GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = DefaultMovement.MaxWalkSpeed;
		Movement->bOrientRotationToMovement = DefaultMovement.OrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = DefaultMovement.UseControllerDesiredRotation;
	}
}

void UWeaponsManagerComponent::EquipWeapon(TSubclassOf<AWeaponBase> WeaponClass)
{
	AWeaponBase* NewWeapon = SpawnWeapon(WeaponClass);
	if (!NewWeapon)
	{
		return;
	}

	// The spawn-each-time style owns a single weapon: drop the previous one.
	if (EquippedWeapon && !Inventory.Contains(EquippedWeapon))
	{
		EquippedWeapon->Destroy();
	}

	EquippedWeapon = NewWeapon;
	ApplyWeapon(EquippedWeapon);
}

void UWeaponsManagerComponent::UnequipWeapon()
{
	if (!EquippedWeapon)
	{
		return;
	}

	Inventory.Remove(EquippedWeapon);
	EquippedWeapon->Destroy();
	EquippedWeapon = nullptr;
	RestoreCharacterDefaults();
}

void UWeaponsManagerComponent::EquipWeaponAlive(TSubclassOf<AWeaponBase> WeaponClass)
{
	if (!OwningCharacter || !WeaponClass)
	{
		return;
	}

	AWeaponBase* WeaponToEquip = nullptr;
	for (AWeaponBase* Weapon : Inventory)
	{
		if (Weapon && Weapon->IsA(WeaponClass))
		{
			WeaponToEquip = Weapon;
			break;
		}
	}

	if (!WeaponToEquip)
	{
		WeaponToEquip = SpawnWeapon(WeaponClass);
		if (!WeaponToEquip)
		{
			return;
		}
		Inventory.Add(WeaponToEquip);
	}

	if (EquippedWeapon && EquippedWeapon != WeaponToEquip)
	{
		EquippedWeapon->SetActorHiddenInGame(true);
		EquippedWeapon->SetActorEnableCollision(false);
	}

	EquippedWeapon = WeaponToEquip;
	EquippedWeapon->SetActorHiddenInGame(false);
	EquippedWeapon->SetActorEnableCollision(true);
	ApplyWeapon(EquippedWeapon);
}

void UWeaponsManagerComponent::UnequipWeaponAlive()
{
	if (!EquippedWeapon)
	{
		return;
	}

	EquippedWeapon->SetActorHiddenInGame(true);
	EquippedWeapon->SetActorEnableCollision(false);
	EquippedWeapon = nullptr;
	RestoreCharacterDefaults();
}
