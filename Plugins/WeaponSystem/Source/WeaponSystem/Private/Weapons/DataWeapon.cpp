#include "Weapons/DataWeapon.h"

#include "Weapons/Components/Attack/BurstAttackModeComponent.h"
#include "Weapons/Components/Attack/ChargingAttackModeComponent.h"
#include "Weapons/Components/Attack/InstantAttackModeComponent.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponViewMotionComponent.h"
#include "WeaponSystemModule.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

ADataWeapon::ADataWeapon()
{
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMeshComponent->SetupAttachment(WeaponMesh);
	StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ViewMotion = CreateDefaultSubobject<UWeaponViewMotionComponent>(TEXT("ViewMotion"));
}

ADataWeapon* ADataWeapon::Spawn(UWorld* World, const FWeaponState& State, AActor* Holder)
{
	if (!World || !State.Data.LoadSynchronous())
	{
		return nullptr;
	}
	ADataWeapon* Weapon = World->SpawnActorDeferred<ADataWeapon>(ADataWeapon::StaticClass(), FTransform::Identity, Holder,
		Cast<APawn>(Holder), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Weapon)
	{
		Weapon->Build(State);
		Weapon->FinishSpawning(FTransform::Identity);
	}
	return Weapon;
}

void ADataWeapon::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Placed in a level with its data set.
	const UWorld* World = GetWorld();
	if (!bBuilt && WeaponData && World && World->IsGameWorld())
	{
		FWeaponState State;
		State.Data = WeaponData.Get();
		Build(State);
	}
}

void ADataWeapon::OnAttachedToHolder(const FTransform& Rest)
{
	ViewMotion->SetRest(Rest);
}

void ADataWeapon::Build(const FWeaponState& State)
{
	UWeaponData* Data = State.Data.LoadSynchronous();
	if (bBuilt || !Data)
	{
		return;
	}
	bBuilt = true;
	WeaponData = Data;
	SetQuirks(State.Quirks);

	if (Data->WeaponMesh)
	{
		WeaponMesh->SetSkeletalMeshAsset(Data->WeaponMesh);
	}
	else if (Data->StaticMesh)
	{
		StaticMeshComponent->SetStaticMesh(Data->StaticMesh);
		StaticMeshComponent->SetRelativeScale3D(Data->StaticMeshScale);
	}

	// Trigger.
	UAttackModeComponentBase* Trigger = nullptr;
	switch (Data->TriggerMode)
	{
	case EWeaponTriggerMode::Burst:
	{
		UBurstAttackModeComponent* Burst = NewObject<UBurstAttackModeComponent>(this, TEXT("Trigger"));
		Burst->ShotsPerBurst = FMath::Max(Data->BurstCount, 1);
		Burst->TimeBetweenBurstShots = FMath::Max(Data->BurstInterval, 0.02f);
		Trigger = Burst;
		break;
	}
	case EWeaponTriggerMode::Charge:
	{
		UChargingAttackModeComponent* Charge = NewObject<UChargingAttackModeComponent>(this, TEXT("Trigger"));
		Charge->MaxChargeTime = FMath::Max(Data->ChargeTime, 0.05f);
		Trigger = Charge;
		break;
	}
	default:
		Trigger = NewObject<UInstantAttackModeComponent>(this, TEXT("Trigger"));
		break;
	}
	Trigger->RegisterComponent();

	// Ammo: a ranged weapon with a magazine.
	if (Data->WeaponType == EWeaponType::Ranged && Data->MaxAmmo > 0)
	{
		UAmmoWeaponComponent* Ammo = NewObject<UAmmoWeaponComponent>(this, TEXT("Ammo"));
		Ammo->ConfigureFromData(*Data, StatMods.Magazine, StatMods.ReloadTime);
		Ammo->RegisterComponent();
	}

	// Durability.
	if (Data->MaxDurability > 0.f)
	{
		UWeaponDurabilityComponent* Durability = NewObject<UWeaponDurabilityComponent>(this, TEXT("Durability"));
		Durability->MaxDurability = Data->MaxDurability;
		Durability->CurrentDurability = Data->MaxDurability;
		Durability->WearPerAttack = Data->WearPerAttack * StatMods.Wear;
		Durability->JamThreshold = Data->WeaponType == EWeaponType::Ranged ? Data->JamThreshold : 0.f;
		Durability->MaxJamChance = FMath::Clamp(Data->MaxJamChance * StatMods.JamChance, 0.f, 1.f);
		Durability->JamClearTime = Data->JamClearTime;
		Durability->WornDamageShare = Data->WornDamageShare;
		Durability->BrokenDamageShare = Data->BrokenDamageShare;
		Durability->JamSound = Data->JamSound;
		Durability->JammedClickSound = Data->EmptySound;
		Durability->BrokenSound = Data->BrokenSound;
		Durability->RegisterComponent();
	}

	ApplyState(State);
	UE_LOG(LogWeaponSystem, Verbose, TEXT("[Weapon] Built %s"), *Data->GetName());
}
