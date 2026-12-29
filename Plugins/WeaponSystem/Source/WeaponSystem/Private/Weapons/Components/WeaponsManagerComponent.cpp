#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/DataWeapon.h"
#include "Weapons/WeaponHitEvents.h"
#include "Weapons/WeaponPickup.h"
#include "WeaponSystemTags.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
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
					// Hands full: the others are left beside the body, a body is searched only once.
					for (AWeaponBase* Left : BodyWeapons->GetAllWeapons())
					{
						BodyWeapons->DropWeapon(Left);
					}
				}
			});
		}
	}

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		TWeakObjectPtr<UWeaponsManagerComponent> WeakThis(this);
		for (const FName& EventName : StowOnEvents)
		{
			const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(EventName, false);
			if (!EventTag.IsValid())
			{
				continue; // the plugin that publishes it is off
			}
			StowHandles.Emplace(EventTag, Bus->SubscribeNative(EventTag, this, [WeakThis](const FEventContext& Context)
			{
				UWeaponsManagerComponent* Self = WeakThis.Get();
				if (Self && (Context.Sender.Get() == Self->GetOwner() || Context.Instigator.Get() == Self->GetOwner()))
				{
					Self->UnequipWeaponAlive();
				}
			}));
		}
	}

	for (const FWeaponState& State : StartingWeapons)
	{
		GiveWeaponFromState(State, /*bEquip*/ EquippedWeapon == nullptr);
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
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : StowHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	StowHandles.Reset();
	// A body taken away does not leave its weapons floating, out of sight, where it was.
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		for (AWeaponBase* Weapon : GetAllWeapons())
		{
			if (IsValid(Weapon))
			{
				Weapon->Destroy();
			}
		}
		Inventory.Reset();
		EquippedWeapon = nullptr;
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
	Weapon->StopEverything();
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
	int32 Moved = 0;
	AWeaponBase* First = nullptr;
	for (AWeaponBase* Weapon : Weapons)
	{
		if (!Receiver->HasRoomForWeapon())
		{
			break;
		}
		if (EquippedWeapon == Weapon)
		{
			EquippedWeapon = nullptr;
			RestoreCharacterDefaults();
		}
		Inventory.Remove(Weapon);
		Receiver->ReceiveWeapon(Weapon);
		Receiver->PublishTaken(Weapon);
		First = First ? First : Weapon;
		++Moved;
	}
	if (First && !Receiver->EquippedWeapon)
	{
		Receiver->EquipCarriedWeapon(First);
	}
	if (Moved > 0)
	{
		OnWeaponsChanged.Broadcast();
		Receiver->OnWeaponsChanged.Broadcast();
	}
	return Moved;
}

bool UWeaponsManagerComponent::HasRoomForWeapon() const
{
	return MaxCarriedWeapons <= 0 || GetAllWeapons().Num() < MaxCarriedWeapons;
}

void UWeaponsManagerComponent::PublishTaken(const AWeaponBase* Weapon) const
{
	WeaponHitEvents::PublishState(Weapon, WeaponSystemTags::Event_Weapon_Taken);
}

AWeaponBase* UWeaponsManagerComponent::GiveWeapon(UWeaponData* Data, bool bEquip)
{
	FWeaponState State;
	State.Data = Data;
	return GiveWeaponFromState(State, bEquip);
}

AWeaponBase* UWeaponsManagerComponent::GiveWeaponFromState(const FWeaponState& State, bool bEquip)
{
	UWorld* World = GetWorld();
	if (!World || !OwningCharacter || !State.IsValid() || !HasRoomForWeapon())
	{
		return nullptr;
	}
	AWeaponBase* Weapon = nullptr;
	if (UClass* WeaponClass = State.WeaponClass.LoadSynchronous())
	{
		Weapon = SpawnWeapon(WeaponClass);
		if (Weapon)
		{
			Weapon->ApplyState(State);
		}
	}
	else
	{
		Weapon = ADataWeapon::Spawn(World, State, OwningCharacter);
	}
	if (!Weapon)
	{
		return nullptr;
	}
	ReceiveWeapon(Weapon);
	PublishTaken(Weapon);
	if (bEquip)
	{
		EquipCarriedWeapon(Weapon);
	}
	OnWeaponsChanged.Broadcast();
	return Weapon;
}

void UWeaponsManagerComponent::StowEquipped()
{
	if (!EquippedWeapon)
	{
		return;
	}
	EquippedWeapon->StopEverything();
	EquippedWeapon->SetActorHiddenInGame(true);
	EquippedWeapon->SetActorEnableCollision(false);
	LastEquipped = EquippedWeapon.Get();
}

void UWeaponsManagerComponent::EquipCarriedWeapon(AWeaponBase* Weapon)
{
	if (!Weapon || !OwningCharacter || Weapon == EquippedWeapon || !Inventory.Contains(Weapon))
	{
		return;
	}
	if (EquippedWeapon)
	{
		StowEquipped();
		RestoreCharacterDefaults();
	}
	EquippedWeapon = Weapon;
	EquippedWeapon->SetActorHiddenInGame(false);
	EquippedWeapon->SetActorEnableCollision(true);
	ApplyWeapon(EquippedWeapon);
	OnWeaponEquipped.Broadcast(EquippedWeapon);
}

void UWeaponsManagerComponent::CycleWeapon(int32 Direction, bool bWithEmptyHands)
{
	const TArray<AWeaponBase*> Weapons = GetAllWeapons();
	if (Weapons.IsEmpty())
	{
		return;
	}
	const int32 Step = Direction < 0 ? -1 : 1;
	const int32 Current = Weapons.IndexOfByKey(EquippedWeapon.Get());
	if (Current == INDEX_NONE)
	{
		EquipCarriedWeapon(Step > 0 ? Weapons[0] : Weapons.Last());
		return;
	}
	const int32 Next = Current + Step;
	if (bWithEmptyHands && !Weapons.IsValidIndex(Next))
	{
		UnequipWeaponAlive();
		return;
	}
	EquipCarriedWeapon(Weapons[(Next + Weapons.Num()) % Weapons.Num()]);
}

void UWeaponsManagerComponent::ToggleHolster()
{
	if (EquippedWeapon)
	{
		UnequipWeaponAlive();
		return;
	}
	const TArray<AWeaponBase*> Weapons = GetAllWeapons();
	if (AWeaponBase* Last = LastEquipped.Get(); Last && Weapons.Contains(Last))
	{
		EquipCarriedWeapon(Last);
	}
	else if (!Weapons.IsEmpty())
	{
		EquipCarriedWeapon(Weapons[0]);
	}
}

bool UWeaponsManagerComponent::RemoveWeapon(AWeaponBase* Weapon, FWeaponState& OutState)
{
	if (!Weapon || !GetAllWeapons().Contains(Weapon))
	{
		return false;
	}
	Weapon->StopEverything();
	OutState = Weapon->CaptureState();
	if (EquippedWeapon == Weapon)
	{
		EquippedWeapon = nullptr;
		RestoreCharacterDefaults();
	}
	Inventory.Remove(Weapon);
	Weapon->Destroy();
	OnWeaponsChanged.Broadcast();
	return true;
}

AWeaponPickup* UWeaponsManagerComponent::DropWeapon(AWeaponBase* Weapon)
{
	Weapon = Weapon ? Weapon : EquippedWeapon.Get();
	const AActor* Holder = GetOwner();
	if (!Weapon || !Holder || !GetAllWeapons().Contains(Weapon))
	{
		return nullptr;
	}
	// Put on the floor before leaving the hands: a drop that fails must not lose the weapon.
	AWeaponPickup* Pickup = AWeaponPickup::DropInFrontOf(*Holder, Weapon->CaptureState());
	if (!Pickup)
	{
		return nullptr;
	}
	WeaponHitEvents::PublishState(Weapon, WeaponSystemTags::Event_Weapon_Dropped);
	FWeaponState Unused;
	RemoveWeapon(Weapon, Unused);
	return Pickup;
}

TArray<FWeaponState> UWeaponsManagerComponent::CaptureWeapons() const
{
	TArray<FWeaponState> States;
	if (EquippedWeapon)
	{
		States.Add(EquippedWeapon->CaptureState());
	}
	for (const AWeaponBase* Weapon : GetAllWeapons())
	{
		if (Weapon != EquippedWeapon)
		{
			States.Add(Weapon->CaptureState());
		}
	}
	return States;
}

void UWeaponsManagerComponent::RestoreWeapons(const TArray<FWeaponState>& States, bool bEquipFirst)
{
	for (AWeaponBase* Weapon : GetAllWeapons())
	{
		FWeaponState Unused;
		RemoveWeapon(Weapon, Unused);
	}
	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		GiveWeaponFromState(States[Index], bEquipFirst && Index == 0);
	}
	OnWeaponsChanged.Broadcast();
}

bool UWeaponsManagerComponent::FindHoldPoint(const AWeaponBase& Weapon, USceneComponent*& OutParent, FName& OutSocket, FTransform& OutRest) const
{
	const UWeaponData* Data = Weapon.WeaponData;
	if (!Weapon.UsesNativeFire() || !Data || !OwningCharacter)
	{
		return false;
	}
	OutSocket = Data->AttachSocketName;
	OutRest = Data->AttachOffset;
	// First person arms, then the body: only if they really have the socket.
	if (!OutSocket.IsNone())
	{
		TInlineComponentArray<USkeletalMeshComponent*> Meshes(OwningCharacter);
		for (USkeletalMeshComponent* Mesh : Meshes)
		{
			if (Mesh && !Data->AttachComponentName.IsNone() && Mesh->GetFName() == Data->AttachComponentName && Mesh->DoesSocketExist(OutSocket))
			{
				OutParent = Mesh;
				return true;
			}
		}
	}
	OutParent = OwningCharacter->GetMesh();
	if (OwningCharacter->IsPlayerControlled() || !OutParent || OutSocket.IsNone() || !OutParent->DoesSocketExist(OutSocket))
	{
		// Without arms to hold it, a player still sees the weapon: in front of the camera.
		if (UCameraComponent* Camera = OwningCharacter->FindComponentByClass<UCameraComponent>())
		{
			OutParent = Camera;
			OutSocket = NAME_None;
			OutRest = Data->CameraOffset;
		}
	}
	return OutParent != nullptr;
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

	USceneComponent* HoldParent = nullptr;
	FName HoldSocket;
	FTransform Rest;
	if (FindHoldPoint(*Weapon, HoldParent, HoldSocket, Rest))
	{
		Weapon->AttachToComponent(HoldParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HoldSocket);
		Weapon->SetActorRelativeTransform(Rest);
		Weapon->OnAttachedToHolder(Rest);
		if (Mesh && Data && Data->AnimInstance)
		{
			Mesh->SetAnimInstanceClass(Data->AnimInstance);
			bAnimChanged = true;
		}
	}
	else if (Mesh)
	{
		Weapon->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetIncludingScale, Data ? Data->AttachSocketName : NAME_None);
		if (Data && Data->AnimInstance)
		{
			Mesh->SetAnimInstanceClass(Data->AnimInstance);
			bAnimChanged = true;
		}
	}

	if (Data && Data->bOverrideMovement)
	{
		if (UCharacterMovementComponent* Movement = OwningCharacter->GetCharacterMovement())
		{
			bMovementChanged = true;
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
		if (DefaultAnimInstance && bAnimChanged)
		{
			Mesh->SetAnimInstanceClass(DefaultAnimInstance);
		}
	}

	if (UCharacterMovementComponent* Movement = bMovementChanged ? OwningCharacter->GetCharacterMovement() : nullptr)
	{
		Movement->MaxWalkSpeed = DefaultMovement.MaxWalkSpeed;
		Movement->bOrientRotationToMovement = DefaultMovement.OrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = DefaultMovement.UseControllerDesiredRotation;
	}
	bAnimChanged = false;
	bMovementChanged = false;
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
		StowEquipped();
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

	StowEquipped();
	EquippedWeapon = nullptr;
	RestoreCharacterDefaults();
}
