#include "PlayerHUDWeaponsBridge.h"

#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/Resources/HeatWeaponComponent.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponTriggerComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/WeaponBase.h"

#define LOCTEXT_NAMESPACE "PlayerHUDWeaponsBridge"

void UPlayerHUDWeaponsBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	if (UWeaponTriggerComponent* Hands = Pawn.FindComponentByClass<UWeaponTriggerComponent>())
	{
		// Same facts, in one place: the line of the weapon plugin is off.
		Hands->bShowStatus = false;
		if (Hands->GetLastCheckTime() != LastCheckTime)
		{
			// The player looks at the weapon: reload with nothing to load, next weapon.
			LastCheckTime = Hands->GetLastCheckTime();
			HUD.WakeElement(HUDElement::Weapon);
		}
	}

	const UWeaponsManagerComponent* Manager = Pawn.FindComponentByClass<UWeaponsManagerComponent>();
	const AWeaponBase* Weapon = Manager ? Manager->GetEquippedWeapon() : nullptr;
	if (!IsValid(Weapon))
	{
		return;
	}

	FHUDWeapon Shown;
	Shown.Name = Weapon->GetDisplayName();

	// Rounds, or heat.
	bool bReloading = false;
	bool bEmpty = false;
	bool bNoReserve = false;
	const UWeaponResourceComponentBase* Resource = Weapon->GetResourceComponent();
	if (const UAmmoWeaponComponent* Ammo = Cast<UAmmoWeaponComponent>(Resource))
	{
		const int32 Rounds = Ammo->GetCurrentAmmo();
		const int32 Reserve = Ammo->GetReserveAmmo();
		Shown.Ammo = FText::AsNumber(Rounds);
		if (Reserve >= 0) // -1 = infinite
		{
			Shown.Reserve = FText::AsNumber(Reserve);
		}
		bReloading = Ammo->IsReloading();
		bEmpty = Rounds <= 0;
		bNoReserve = Reserve == 0;
	}
	else if (const UHeatWeaponComponent* Heat = Cast<UHeatWeaponComponent>(Resource))
	{
		// Steps of ten: a value that changes all the time would keep the weapon on screen.
		const float Share = Heat->MaxHeat > 0.f ? Heat->CurrentHeat / Heat->MaxHeat : 0.f;
		const int32 Percent = FMath::RoundToInt(FMath::Clamp(Share, 0.f, 1.f) * 10.f) * 10;
		if (Percent > 0)
		{
			Shown.Reserve = FText::Format(GameText::Get(TEXT("HUD.Weapon.Heat"), LOCTEXT("Heat", "heat {0}%")), FText::AsNumber(Percent));
		}
	}

	// Wear.
	bool bJammed = false;
	bool bBroken = false;
	if (const UWeaponDurabilityComponent* Durability = Weapon->FindComponentByClass<UWeaponDurabilityComponent>())
	{
		Shown.Condition = Durability->GetDurabilityPercent();
		bBroken = Durability->IsBroken();
		bJammed = Durability->IsJammed();
		switch (Durability->GetCondition())
		{
		case EWeaponCondition::Worn:
			Shown.Status = GameText::Get(TEXT("HUD.Weapon.Worn"), LOCTEXT("Worn", "Worn"));
			break;
		case EWeaponCondition::Damaged:
			Shown.Status = GameText::Get(TEXT("HUD.Weapon.Damaged"), LOCTEXT("Damaged", "Damaged"));
			Shown.Alert = EHUDAlert::Low;
			break;
		default:
			break;
		}
		if (bJammed && Durability->IsClearingJam())
		{
			bJammed = false;
			Shown.Status = GameText::Get(TEXT("HUD.Weapon.Clearing"), LOCTEXT("Clearing", "Clearing the jam..."));
			Shown.Alert = EHUDAlert::Low;
		}
	}

	// What stops it from firing comes first.
	if (bBroken)
	{
		Shown.Status = GameText::Get(TEXT("HUD.Weapon.Broken"), LOCTEXT("Broken", "Broken"));
		Shown.Alert = EHUDAlert::Critical;
	}
	else if (bJammed)
	{
		Shown.Status = GameText::Get(TEXT("HUD.Weapon.Jammed"), LOCTEXT("Jammed", "Jammed: reload to clear it"));
		Shown.Alert = EHUDAlert::Critical;
	}
	else if (bReloading)
	{
		Shown.Status = GameText::Get(TEXT("HUD.Weapon.Reloading"), LOCTEXT("Reloading", "Reloading..."));
	}
	else if (bEmpty)
	{
		Shown.Status = bNoReserve
			? GameText::Get(TEXT("HUD.Weapon.NoAmmo"), LOCTEXT("NoAmmo", "No rounds left"))
			: GameText::Get(TEXT("HUD.Weapon.Empty"), LOCTEXT("Empty", "Empty: reload"));
		Shown.Alert = EHUDAlert::Critical;
	}
	HUD.SetWeapon(Shown);
}

#undef LOCTEXT_NAMESPACE
