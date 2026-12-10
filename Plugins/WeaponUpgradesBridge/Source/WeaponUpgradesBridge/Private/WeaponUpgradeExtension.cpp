#include "WeaponUpgradeExtension.h"

#include "GameFramework/Actor.h"
#include "Text/GameTextSettings.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/WeaponBase.h"

#define LOCTEXT_NAMESPACE "WeaponUpgrades"

namespace WeaponUpgradeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_Magazine, "Stat.Weapon.Magazine", "Rounds in a magazine.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_ReloadTime, "Stat.Weapon.ReloadTime", "Seconds to reload.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_Reserve, "Stat.Weapon.Reserve", "Spare rounds a weapon keeps itself.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_Durability, "Stat.Weapon.Durability", "Maximum durability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_Wear, "Stat.Weapon.Wear", "Durability lost per attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_JamChance, "Stat.Weapon.JamChance", "Jam chance of a worn weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_JamClearTime, "Stat.Weapon.JamClearTime", "Seconds to clear a jam.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Weapon_Spread, "Stat.Weapon.Spread", "Spread multiplier of a worn weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Action_RepairWeapon, "Upgrade.Action.RepairWeapon", "Recipe action: repair the most worn weapon carried.");
}

void UWeaponUpgradeExtension::ApplyUpgrades(AActor* Actor)
{
	UWeaponsManagerComponent* Manager = Actor ? Actor->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager)
	{
		return;
	}
	Manager->OnWeaponEquipped.AddUniqueDynamic(this, &UWeaponUpgradeExtension::HandleWeaponEquipped);
	for (AWeaponBase* Weapon : Manager->GetAllWeapons())
	{
		ApplyToWeapon(Weapon);
	}
}

void UWeaponUpgradeExtension::ForgetActor(AActor* Actor)
{
	if (UWeaponsManagerComponent* Manager = Actor ? Actor->FindComponentByClass<UWeaponsManagerComponent>() : nullptr)
	{
		Manager->OnWeaponEquipped.RemoveDynamic(this, &UWeaponUpgradeExtension::HandleWeaponEquipped);
	}
	PruneBaselines();
}

void UWeaponUpgradeExtension::HandleWeaponEquipped(AWeaponBase* Weapon)
{
	ApplyToWeapon(Weapon);
}

void UWeaponUpgradeExtension::ApplyToWeapon(AWeaponBase* Weapon)
{
	if (!Weapon)
	{
		return;
	}
	using namespace WeaponUpgradeTags;
	const UWeaponData* Data = Weapon->WeaponData;

	TInlineComponentArray<UAmmoWeaponComponent*> AmmoComponents(Weapon);
	for (UAmmoWeaponComponent* Ammo : AmmoComponents)
	{
		const float BaseMagazine = GetBaseline(Ammo, TEXT("MaxMagazineSize"), static_cast<float>(Ammo->MaxMagazineSize));
		Ammo->MaxMagazineSize = FMath::Max(1, FMath::RoundToInt(GetStat(Stat_Weapon_Magazine, BaseMagazine, Data)));
		Ammo->CurrentMagazine = FMath::Min(Ammo->CurrentMagazine, Ammo->MaxMagazineSize);

		// A component that reads the weapon data's reload time gets an explicit one from now on.
		const float AuthoredReload = Ammo->ReloadTime >= 0.f ? Ammo->ReloadTime : (Data ? Data->ReloadTime : 0.f);
		const float BaseReload = GetBaseline(Ammo, TEXT("ReloadTime"), AuthoredReload);
		Ammo->ReloadTime = FMath::Max(0.f, GetStat(Stat_Weapon_ReloadTime, BaseReload, Data));

		const float BaseReserve = GetBaseline(Ammo, TEXT("MaxReserveAmmo"), static_cast<float>(Ammo->MaxReserveAmmo));
		if (BaseReserve >= 0.f)
		{
			Ammo->MaxReserveAmmo = FMath::Max(0, FMath::RoundToInt(GetStat(Stat_Weapon_Reserve, BaseReserve, Data)));
			Ammo->CurrentReserveAmmo = FMath::Min(Ammo->CurrentReserveAmmo, Ammo->MaxReserveAmmo);
		}
		Ammo->SetCurrentAmmo(Ammo->CurrentMagazine);
	}

	TInlineComponentArray<UWeaponDurabilityComponent*> DurabilityComponents(Weapon);
	for (UWeaponDurabilityComponent* Durability : DurabilityComponents)
	{
		const float Condition = Durability->GetDurabilityPercent();
		Durability->MaxDurability = FMath::Max(1.f, GetStat(Stat_Weapon_Durability, GetBaseline(Durability, TEXT("MaxDurability"), Durability->MaxDurability), Data));
		Durability->WearPerAttack = FMath::Max(0.f, GetStat(Stat_Weapon_Wear, GetBaseline(Durability, TEXT("WearPerAttack"), Durability->WearPerAttack), Data));
		Durability->MaxJamChance = FMath::Clamp(GetStat(Stat_Weapon_JamChance, GetBaseline(Durability, TEXT("MaxJamChance"), Durability->MaxJamChance), Data), 0.f, 1.f);
		Durability->JamClearTime = FMath::Max(0.f, GetStat(Stat_Weapon_JamClearTime, GetBaseline(Durability, TEXT("JamClearTime"), Durability->JamClearTime), Data));
		Durability->MaxSpreadMultiplier = FMath::Max(1.f, GetStat(Stat_Weapon_Spread, GetBaseline(Durability, TEXT("MaxSpreadMultiplier"), Durability->MaxSpreadMultiplier), Data));
		// A sturdier frame keeps the weapon's condition in percent.
		Durability->SetDurability(Condition * Durability->MaxDurability);
	}
}

bool UWeaponUpgradeExtension::HandlesAction(FGameplayTag Action) const
{
	return Action.MatchesTagExact(WeaponUpgradeTags::Upgrade_Action_RepairWeapon);
}

bool UWeaponUpgradeExtension::CanPerformAction(FGameplayTag Action, const AActor* User, FText& OutReason) const
{
	if (!FindMostWorn(User))
	{
		OutReason = GameText::Get(TEXT("Upgrades.Reason.NothingToRepair"), LOCTEXT("NothingToRepair", "No worn weapon on you"));
		return false;
	}
	return true;
}

void UWeaponUpgradeExtension::PerformAction(FGameplayTag Action, float Magnitude, AActor* User, AActor* Station)
{
	if (UWeaponDurabilityComponent* Durability = FindMostWorn(User))
	{
		if (Magnitude <= 0.f)
		{
			Durability->SetDurability(Durability->MaxDurability);
		}
		else
		{
			Durability->Repair(Magnitude);
		}
	}
}

UWeaponDurabilityComponent* UWeaponUpgradeExtension::FindMostWorn(const AActor* Actor)
{
	const UWeaponsManagerComponent* Manager = Actor ? Actor->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
	if (!Manager)
	{
		return nullptr;
	}
	UWeaponDurabilityComponent* Worst = nullptr;
	for (AWeaponBase* Weapon : Manager->GetAllWeapons())
	{
		UWeaponDurabilityComponent* Durability = Weapon ? Weapon->FindComponentByClass<UWeaponDurabilityComponent>() : nullptr;
		if (Durability && Durability->GetDurabilityPercent() < 0.999f
			&& (!Worst || Durability->GetDurabilityPercent() < Worst->GetDurabilityPercent()))
		{
			Worst = Durability;
		}
	}
	return Worst;
}

#undef LOCTEXT_NAMESPACE
