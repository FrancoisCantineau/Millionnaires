#include "Weapons/Data/WeaponQuirk.h"

#include "Weapons/Data/WeaponData.h"

void FWeaponStatMods::Combine(const FWeaponStatMods& Other)
{
	Damage *= Other.Damage;
	Spread *= Other.Spread;
	Rate *= Other.Rate;
	Recoil *= Other.Recoil;
	Noise *= Other.Noise;
	Wear *= Other.Wear;
	JamChance *= Other.JamChance;
	ReloadTime *= Other.ReloadTime;
	Magazine *= Other.Magazine;
}

bool UWeaponQuirk::Fits(const UWeaponData* Data) const
{
	if (!Data)
	{
		return false;
	}
	return Data->WeaponType == EWeaponType::Melee ? bForMelee : bForRanged;
}

UWeaponQuirk* UWeaponQuirk::Roll(const TArray<TObjectPtr<UWeaponQuirk>>& Quirks, const UWeaponData* Data, FRandomStream& Random)
{
	float Total = 0.f;
	for (const TObjectPtr<UWeaponQuirk>& Quirk : Quirks)
	{
		Total += Quirk && Quirk->Fits(Data) ? FMath::Max(Quirk->Weight, 0.f) : 0.f;
	}
	if (Total <= 0.f)
	{
		return nullptr;
	}
	float Pick = Random.FRand() * Total;
	UWeaponQuirk* Last = nullptr;
	for (const TObjectPtr<UWeaponQuirk>& Quirk : Quirks)
	{
		if (!Quirk || !Quirk->Fits(Data) || Quirk->Weight <= 0.f)
		{
			continue;
		}
		Last = Quirk.Get();
		Pick -= Quirk->Weight;
		if (Pick <= 0.f)
		{
			break;
		}
	}
	return Last;
}
