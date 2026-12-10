#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"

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

	if (bTakeWeaponsFromSearchedBodies && !LootTakenEvent.IsNone())
	{
		LootTakenTag = FGameplayTag::RequestGameplayTag(LootTakenEvent, false);
		UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
		if (LootTakenTag.IsValid() && Bus)
		{
			TWeakObjectPtr<UWeaponsManagerComponent> WeakThis(this);
			const FGameplayTag BodyTag = FGameplayTag::RequestGameplayTag(BodyContainerTag, false);
			LootTakenHandle = Bus->SubscribeNative(LootTakenTag, this, [WeakThis, BodyTag](const FEventContext& Context)
			{
				UWeaponsManagerComponent* Self = WeakThis.Get();
				AActor* Body = Context.Sender.Get();
				if (!Self || !Body || Context.Instigator.Get() != Self->GetOwner() || Body == Self->GetOwner())
				{
					return;
				}
				if (BodyTag.IsValid() && !Context.AdditionalTags.HasTag(BodyTag))
				{
					return;
				}
				if (UWeaponsManagerComponent* BodyWeapons = Body->FindComponentByClass<UWeaponsManagerComponent>())
				{
					BodyWeapons->TransferWeaponsTo(Self);
				}
			});
		}
	}
}

void UWeaponsManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LootTakenHandle.IsValid())
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->Unsubscribe(LootTakenTag, LootTakenHandle);
		}
		LootTakenHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

TArray<AWeaponBase*> UWeaponsManagerComponent::GetAllWeapons() const
{
	TArray<AWeaponBase*> Result;
	for (AWeaponBase* Weapon : Inventory)
	{
		if (Weapon)
		{
			Result.AddUnique(Weapon);
		}
	}
	if (EquippedWeapon)
	{
		Result.AddUnique(EquippedWeapon);
	}
	return Result;
}

void UWeaponsManagerComponent::ReceiveWeapon(AWeaponBase* Weapon)
{
	if (!Weapon)
	{
		return;
	}
	Weapon->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Weapon->SetOwner(GetOwner());
	Weapon->SetInstigator(Cast<APawn>(GetOwner()));
	Weapon->SetActorHiddenInGame(true);
	Weapon->SetActorEnableCollision(false);
	if (USkeletalMeshComponent* Mesh = OwningCharacter ? OwningCharacter->GetMesh() : nullptr)
	{
		const UWeaponData* Data = Weapon->WeaponData;
		Weapon->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale, Data ? Data->AttachSocketName : NAME_None);
	}
	Inventory.AddUnique(Weapon);
}

int32 UWeaponsManagerComponent::TransferWeaponsTo(UWeaponsManagerComponent* Receiver)
{
	if (!Receiver || Receiver == this)
	{
		return 0;
	}
	const TArray<AWeaponBase*> Weapons = GetAllWeapons();
	if (Weapons.IsEmpty())
	{
		return 0;
	}
	if (EquippedWeapon)
	{
		EquippedWeapon = nullptr;
		RestoreCharacterDefaults();
	}
	Inventory.Reset();

	for (AWeaponBase* Weapon : Weapons)
	{
		Receiver->ReceiveWeapon(Weapon);
	}
	if (!Receiver->EquippedWeapon)
	{
		Receiver->EquipWeaponAlive(Weapons[0]->GetClass());
	}
	return Weapons.Num();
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
	OnWeaponEquipped.Broadcast(EquippedWeapon);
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
	OnWeaponEquipped.Broadcast(EquippedWeapon);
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
