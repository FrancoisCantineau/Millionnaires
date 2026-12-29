#include "WeaponSystemModule.h"
#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Components/WeaponsManagerComponent.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/WeaponBase.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

namespace WeaponSystemConsolePrivate
{
	UWeaponsManagerComponent* GetManager(UWorld* World)
	{
		APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		UWeaponsManagerComponent* Manager = Pawn ? Pawn->FindComponentByClass<UWeaponsManagerComponent>() : nullptr;
		if (!Manager)
		{
			UE_LOG(LogWeaponSystem, Warning, TEXT("The player has no Weapons Manager component."));
		}
		return Manager;
	}

	UWeaponDurabilityComponent* GetDurability(UWorld* World)
	{
		const UWeaponsManagerComponent* Manager = GetManager(World);
		const AWeaponBase* Weapon = Manager ? Manager->GetEquippedWeapon() : nullptr;
		return Weapon ? Weapon->GetDurability() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GWeaponsList(
	TEXT("weapons.list"),
	TEXT("Lists the weapons the player carries (wear, repair ceiling, rounds, jam, quirks)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UWeaponsManagerComponent* Manager = WeaponSystemConsolePrivate::GetManager(World);
		if (!Manager)
		{
			return;
		}
		for (const AWeaponBase* Weapon : Manager->GetAllWeapons())
		{
			const FWeaponState State = Weapon->CaptureState();
			UE_LOG(LogWeaponSystem, Display, TEXT("  %s%s  condition %.2f (ceiling %.2f)  magazine %d%s"),
				Weapon == Manager->GetEquippedWeapon() ? TEXT("* ") : TEXT("  "), *Weapon->GetDisplayName().ToString(),
				State.Condition, State.RepairCeiling, State.Magazine, State.bJammed ? TEXT("  JAMMED") : TEXT(""));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWeaponsGive(
	TEXT("weapons.give"),
	TEXT("weapons.give <path of a Weapon Data asset> [condition 0-1]: gives a data weapon to the player."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UWeaponsManagerComponent* Manager = WeaponSystemConsolePrivate::GetManager(World);
		if (!Manager || Args.IsEmpty())
		{
			return;
		}
		// "/Game/Folder/DA_X" is enough: the object has the name of the asset.
		const FString Path = Args[0].Contains(TEXT(".")) ? Args[0] : FString::Printf(TEXT("%s.%s"), *Args[0], *FPaths::GetBaseFilename(Args[0]));
		FWeaponState State;
		State.Data = LoadObject<UWeaponData>(nullptr, *Path);
		State.Condition = Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : -1.f;
		if (!Manager->GiveWeaponFromState(State))
		{
			UE_LOG(LogWeaponSystem, Warning, TEXT("Not given: unknown asset (%s) or hands full."), *Path);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWeaponsWear(
	TEXT("weapons.wear"),
	TEXT("weapons.wear <0-1>: sets the condition of the weapon in hand (0 = broken)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UWeaponDurabilityComponent* Durability = WeaponSystemConsolePrivate::GetDurability(World);
		if (Durability && !Args.IsEmpty())
		{
			Durability->SetDurability(FCString::Atof(*Args[0]) * Durability->MaxDurability);
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GWeaponsPatch(
	TEXT("weapons.patch"),
	TEXT("weapons.patch <points>: makeshift repair of the weapon in hand (lowers its ceiling). No argument = overhaul."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UWeaponDurabilityComponent* Durability = WeaponSystemConsolePrivate::GetDurability(World))
		{
			if (Args.IsEmpty())
			{
				Durability->Overhaul();
			}
			else
			{
				Durability->PatchUp(FCString::Atof(*Args[0]));
			}
		}
	}));
