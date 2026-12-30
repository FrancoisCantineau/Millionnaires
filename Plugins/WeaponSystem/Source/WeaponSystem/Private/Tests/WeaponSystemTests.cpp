#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckWeaponsWear, "GameCheck.Weapons.Wear", GameTest::Flags)
bool FGameCheckWeaponsWear::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	AActor* Holder = Test.Begin(*this) ? Test.Spawn<AActor>() : nullptr;
	if (!Holder)
	{
		return false;
	}
	UWeaponDurabilityComponent* Weapon = FGameTestWorld::AddComponent<UWeaponDurabilityComponent>(*Holder, [](UWeaponDurabilityComponent& Setup)
	{
		Setup.MaxDurability = 100.f;
		Setup.CurrentDurability = 100.f;
		Setup.WearPerAttack = 10.f;
		Setup.MaxJamChance = 0.f; // no dice in a test
		Setup.JamClearTime = 1.f;
	});
	int32 Uses = 0;
	while (Weapon->TryUse() && Uses < 100)
	{
		++Uses;
	}
	TestEqual(TEXT("Ten uses"), Uses, 10);
	TestTrue(TEXT("Then broken"), Weapon->IsBroken() && Weapon->GetCondition() == EWeaponCondition::Broken);

	Weapon->PatchUp(1000.f);
	TestTrue(TEXT("Patched up: works, not like new"), Weapon->TryUse() && Weapon->GetDurabilityPercent() < 1.f);
	const float Ceiling = Weapon->RepairCeiling;
	Weapon->SetDurability(10.f);
	Weapon->PatchUp(1000.f);
	TestTrue(TEXT("Each patch holds less"), Weapon->RepairCeiling < Ceiling);
	Weapon->Overhaul();
	TestEqual(TEXT("The workbench makes it new"), Weapon->GetDurabilityPercent(), 1.f);

	Weapon->SetJammed(true);
	TestFalse(TEXT("Jammed: nothing comes out"), Weapon->TryUse());
	Weapon->ClearJam();
	TestTrue(TEXT("Clearing it takes a moment"), Weapon->IsJammed());
	Test.Tick(1.5f);
	TestTrue(TEXT("Cleared"), !Weapon->IsJammed() && Weapon->TryUse());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckWeaponsAmmo, "GameCheck.Weapons.Ammo", GameTest::Flags)
bool FGameCheckWeaponsAmmo::RunTest(const FString& Parameters)
{
	FGameTestWorld Test;
	AActor* Holder = Test.Begin(*this) ? Test.Spawn<AActor>() : nullptr;
	if (!Holder)
	{
		return false;
	}
	UAmmoWeaponComponent* Ammo = FGameTestWorld::AddComponent<UAmmoWeaponComponent>(*Holder, [](UAmmoWeaponComponent& Setup)
	{
		Setup.MaxMagazineSize = 6;
		Setup.CurrentMagazine = 6;
		Setup.MaxReserveAmmo = 20;
		Setup.CurrentReserveAmmo = 8;
		Setup.ReloadTime = 1.f;
	});
	int32 Shots = 0;
	while (Ammo->Consume() && Shots < 100)
	{
		++Shots;
	}
	TestEqual(TEXT("Six shots"), Shots, 6);

	Ammo->Reload();
	TestTrue(TEXT("Reloading: no shot"), Ammo->IsReloading() && !Ammo->Consume());
	Test.Tick(1.5f);
	TestTrue(TEXT("Six from the pocket, two left"), Ammo->GetCurrentAmmo() == 6 && Ammo->GetReserveAmmo() == 2);

	Ammo->SetCurrentAmmo(0);
	Ammo->Reload();
	Ammo->CancelReload();
	Test.Tick(1.5f);
	TestTrue(TEXT("Interrupted: nothing loaded, nothing lost"), Ammo->GetCurrentAmmo() == 0 && Ammo->GetReserveAmmo() == 2);
	Ammo->Reload();
	Test.Tick(1.5f);
	TestTrue(TEXT("The last two"), Ammo->GetCurrentAmmo() == 2 && Ammo->GetReserveAmmo() == 0 && !Ammo->CanReload());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
