#include "WeaponItemFragment.h"

#include "ItemDefinition.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/Data/WeaponQuirk.h"

const UWeaponItemFragment* UWeaponItemFragment::Find(const UItemDefinition* Item)
{
	const UWeaponItemFragment* Fragment = Item ? Item->FindFragment<UWeaponItemFragment>() : nullptr;
	return Fragment && Fragment->WeaponData ? Fragment : nullptr;
}

FWeaponState UWeaponItemFragment::MakeState(const UItemDefinition* Item, float Condition)
{
	FWeaponState State;
	if (const UWeaponItemFragment* Fragment = Find(Item))
	{
		State.Data = Fragment->WeaponData.Get();
		State.Condition = FMath::Clamp(Condition, 0.f, 1.f);
		State.Magazine = 0;
		State.Origin = TSoftObjectPtr<UObject>(FSoftObjectPath(Item));
	}
	return State;
}

FWeaponState UWeaponItemFragment::RollFound(const UItemDefinition* Item, FRandomStream& Random)
{
	const UWeaponItemFragment* Fragment = Find(Item);
	if (!Fragment)
	{
		return FWeaponState();
	}
	FWeaponState State = MakeState(Item, Random.FRandRange(static_cast<float>(Fragment->ConditionRange.X), static_cast<float>(Fragment->ConditionRange.Y)));
	const float Share = Random.FRandRange(static_cast<float>(Fragment->MagazineRange.X), static_cast<float>(Fragment->MagazineRange.Y));
	State.Magazine = FMath::RoundToInt(static_cast<float>(Fragment->WeaponData->MaxAmmo) * FMath::Clamp(Share, 0.f, 1.f));
	if (Random.FRand() < Fragment->QuirkChance)
	{
		if (UWeaponQuirk* Quirk = UWeaponQuirk::Roll(Fragment->Quirks, Fragment->WeaponData, Random))
		{
			State.Quirks.Add(Quirk);
		}
	}
	return State;
}
