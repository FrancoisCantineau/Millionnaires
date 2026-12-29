#include "WeaponSaveComponent.h"

#include "GameFramework/Pawn.h"
#include "StructUtils/InstancedStruct.h"
#include "Weapons/Components/WeaponsManagerComponent.h"

UWeaponSaveComponent::UWeaponSaveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FInstancedStruct UWeaponSaveComponent::CaptureState_Implementation() const
{
	const UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager)
	{
		return FInstancedStruct();
	}
	FCarriedWeaponsSaveData Data;
	Data.Weapons = Manager->CaptureWeapons();
	Data.bInHand = Manager->GetEquippedWeapon() != nullptr;
	return FInstancedStruct::Make(Data);
}

void UWeaponSaveComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	UWeaponsManagerComponent* Manager = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	const FCarriedWeaponsSaveData* Data = InState.GetPtr<FCarriedWeaponsSaveData>();
	if (!Manager || !Data)
	{
		return;
	}
	// A body put back by the save has nobody to hold anything.
	const APawn* Pawn = Cast<APawn>(GetOwner());
	Manager->RestoreWeapons(Data->Weapons, Data->bInHand && Pawn && Pawn->GetController());
}
