#include "Weapons/WeaponPickup.h"

#include "Text/GameTextSettings.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/Data/WeaponQuirk.h"
#include "Weapons/WeaponBase.h"

#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "WeaponPickup"

namespace WeaponPickupPrivate
{
	constexpr float DropDistance = 90.f;
	constexpr float FloorReach = 600.f;
}

AWeaponPickup::AWeaponPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	Grip = CreateDefaultSubobject<USphereComponent>(TEXT("Grip"));
	Grip->InitSphereRadius(22.f);
	Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Grip->SetCollisionObjectType(ECC_WorldDynamic);
	Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
	Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = Grip;

	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	StaticMesh->SetupAttachment(Grip);
	StaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(Grip);
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWeaponPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshMesh();
}

void AWeaponPickup::SetWeapon(const FWeaponState& State)
{
	Weapon = State;
	RefreshMesh();
}

void AWeaponPickup::RefreshMesh()
{
	const UWeaponData* Data = Weapon.Data.LoadSynchronous();
	if (!Data)
	{
		const UClass* WeaponClass = Weapon.WeaponClass.LoadSynchronous();
		const AWeaponBase* Defaults = WeaponClass ? WeaponClass->GetDefaultObject<AWeaponBase>() : nullptr;
		Data = Defaults ? Defaults->WeaponData.Get() : nullptr;
	}
	// The static version if there is one: a skeletal mesh lying there has no use.
	StaticMesh->SetStaticMesh(Data ? Data->StaticMesh.Get() : nullptr);
	StaticMesh->SetRelativeScale3D(Data ? Data->StaticMeshScale : FVector::OneVector);
	SkeletalMesh->SetSkeletalMeshAsset(Data && !Data->StaticMesh ? Data->WeaponMesh : nullptr);
}

AWeaponPickup* AWeaponPickup::DropInFrontOf(const AActor& Holder, const FWeaponState& State)
{
	UWorld* World = Holder.GetWorld();
	if (!World || !State.IsValid())
	{
		return nullptr;
	}
	using namespace WeaponPickupPrivate;
	FVector Eyes;
	FRotator View;
	Holder.GetActorEyesViewPoint(Eyes, View);
	const FVector Forward = FRotator(0.f, View.Yaw, 0.f).Vector();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponDrop), false, &Holder);
	const FVector Start = Holder.GetActorLocation();
	FVector Spot = Start + Forward * DropDistance;
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, Spot, ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint - Forward * 25.f; // this side of the wall
	}
	if (World->LineTraceSingleByChannel(Hit, Spot, Spot - FVector(0.f, 0.f, FloorReach), ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint + FVector(0.f, 0.f, 6.f);
	}

	// On its side.
	const FTransform Transform(FRotator(0.f, View.Yaw + 70.f, 90.f), Spot);
	AWeaponPickup* Pickup = World->SpawnActorDeferred<AWeaponPickup>(AWeaponPickup::StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Pickup)
	{
		Pickup->Weapon = State;
		Pickup->FinishSpawning(Transform);
	}
	return Pickup;
}

FText AWeaponPickup::GetInteractionDisplayName_Implementation() const
{
	const UWeaponData* Data = Weapon.Data.LoadSynchronous();
	const FText Name = Data ? Data->WeaponName : GameText::Get(TEXT("Weapon.Unknown"), LOCTEXT("Weapon", "Weapon"));
	if (Weapon.Condition < 0.f)
	{
		return Name;
	}
	const EWeaponCondition Condition = Weapon.Condition <= 0.f ? EWeaponCondition::Broken
		: Weapon.Condition < 0.3f ? EWeaponCondition::Damaged
		: Weapon.Condition < 0.7f ? EWeaponCondition::Worn : EWeaponCondition::Good;
	return FText::Format(GameText::Get(TEXT("Weapon.Pickup"), LOCTEXT("Pickup", "{0}, {1}")), Name, UWeaponDurabilityComponent::GetConditionText(Condition));
}

void AWeaponPickup::Interact_Implementation(AActor* Interactor)
{
	UWeaponsManagerComponent* Manager = Interactor ? Interactor->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager || !Weapon.IsValid())
	{
		return;
	}
	if (!Manager->HasRoomForWeapon())
	{
		// Exchange: the weapon in hand takes this one's place on the floor.
		if (!Manager->DropWeapon())
		{
			return;
		}
	}
	if (Manager->GiveWeaponFromState(Weapon))
	{
		Destroy();
	}
}

#undef LOCTEXT_NAMESPACE
