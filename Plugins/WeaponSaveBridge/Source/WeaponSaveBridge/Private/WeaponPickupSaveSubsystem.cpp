#include "WeaponPickupSaveSubsystem.h"

#include "Weapons/WeaponPickup.h"

UWeaponPickupSaveSubsystem::UWeaponPickupSaveSubsystem()
{
	RecordKey = TEXT("WeaponPickups");
	TrackedClass = AWeaponPickup::StaticClass();
	bRecreateSpawned = true;
}

FInstancedStruct UWeaponPickupSaveSubsystem::CaptureActor(const AActor& Actor) const
{
	FWeaponPickupSaveData Data;
	Data.Weapon = CastChecked<AWeaponPickup>(&Actor)->Weapon;
	return FInstancedStruct::Make(Data);
}

void UWeaponPickupSaveSubsystem::RestoreActor(AActor& Actor, const FInstancedStruct& State)
{
	if (const FWeaponPickupSaveData* Data = State.GetPtr<FWeaponPickupSaveData>())
	{
		CastChecked<AWeaponPickup>(&Actor)->SetWeapon(Data->Weapon);
	}
}
