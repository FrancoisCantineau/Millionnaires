#include "ZeroGravityWeaponsBridge.h"

#include "ZeroGravityRecoilComponent.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Weapons/WeaponBase.h"

bool UZeroGravityWeaponsBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UZeroGravityWeaponsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	SpawnHandle = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UZeroGravityWeaponsBridge::HandleActorSpawned));
	for (TActorIterator<AWeaponBase> It(&InWorld); It; ++It)
	{
		AddRecoil(*It);
	}
}

void UZeroGravityWeaponsBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandle);
	}
	SpawnHandle.Reset();
	Super::Deinitialize();
}

void UZeroGravityWeaponsBridge::HandleActorSpawned(AActor* Actor)
{
	AddRecoil(Actor);
}

void UZeroGravityWeaponsBridge::AddRecoil(AActor* Actor)
{
	AWeaponBase* Weapon = Cast<AWeaponBase>(Actor);
	if (!Weapon || Weapon->FindComponentByClass<UZeroGravityRecoilComponent>())
	{
		return;
	}
	UZeroGravityRecoilComponent* Recoil = NewObject<UZeroGravityRecoilComponent>(Weapon, TEXT("ZeroGravityRecoil"));
	Recoil->RegisterComponent();
}
