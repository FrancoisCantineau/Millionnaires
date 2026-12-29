/*
 * Millionaire Project, 2025
 * Created by:  "Francois"
 * Class: "AmmoWeaponComponent" Source
 * Notes: Magazine and reserve ammo, timed reload.
 */

#include "Weapons/Components/Resources/AmmoWeaponComponent.h"
#include "WeaponSystemModule.h"
#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/Interfaces/WeaponAmmoSourceInterface.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "WeaponSystemTags.h"
#include "Weapons/WeaponHitEvents.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"

UAmmoWeaponComponent::UAmmoWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAmmoWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentMagazine = FMath::Clamp(CurrentMagazine, 0, MaxMagazineSize);
	Broadcast();
}

void UAmmoWeaponComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UAmmoWeaponComponent::ConfigureFromData(const UWeaponData& Data, float MagazineScale, float ReloadScale)
{
	MaxMagazineSize = FMath::Max(1, FMath::RoundToInt(static_cast<float>(Data.MaxAmmo) * MagazineScale));
	CurrentMagazine = FMath::Clamp(Data.BaseAmmo, 0, MaxMagazineSize);
	AmmoType = Data.AmmoType;
	MaxReserveAmmo = Data.SpareAmmo;
	CurrentReserveAmmo = FMath::Max(Data.SpareAmmo, 0);
	ReloadTime = FMath::Max(Data.ReloadTime * ReloadScale, 0.f);
	bLoadsOneByOne = Data.bLoadsOneByOne;
	bAutoReload = false; // ammo is rare: an empty weapon stays empty until the player decides
	EmptySound = Data.EmptySound;
	ReloadSound = Data.ReloadSound;
}

void UAmmoWeaponComponent::RestoreRounds(int32 Magazine, int32 Reserve)
{
	if (Magazine >= 0)
	{
		CurrentMagazine = FMath::Min(Magazine, MaxMagazineSize);
	}
	if (Reserve >= 0 && MaxReserveAmmo != -1)
	{
		CurrentReserveAmmo = Reserve;
	}
	Broadcast();
}

int32 UAmmoWeaponComponent::Unload()
{
	CancelReload();
	const int32 Rounds = CurrentMagazine;
	CurrentMagazine = 0;
	Broadcast();
	return Rounds;
}

void UAmmoWeaponComponent::Broadcast()
{
	ChangesApplied(CurrentMagazine, MaxMagazineSize);
}

bool UAmmoWeaponComponent::CanConsume() const
{
	return !bIsReloading && CurrentMagazine >= AmmoPerShot;
}

bool UAmmoWeaponComponent::Consume()
{
	if (!CanConsume())
	{
		if (!bIsReloading && CurrentMagazine < AmmoPerShot)
		{
			if (EmptySound && OwnerWeapon)
			{
				UGameplayStatics::PlaySoundAtLocation(this, EmptySound, OwnerWeapon->GetActorLocation());
			}
			WeaponHitEvents::PublishState(OwnerWeapon, WeaponSystemTags::Event_Weapon_Empty, static_cast<float>(FMath::Max(GetReserveAmmo(), -1)));
			if (bAutoReload && CanReload())
			{
				Reload();
			}
		}
		return false;
	}

	CurrentMagazine -= AmmoPerShot;
	Broadcast();

	if (CurrentMagazine < AmmoPerShot && bAutoReload && CanReload())
	{
		Reload();
	}
	return true;
}

UObject* UAmmoWeaponComponent::FindAmmoSource() const
{
	if (!AmmoType.IsValid() || !OwnerWeapon)
	{
		return nullptr;
	}
	return IWeaponAmmoSourceInterface::FindSource(OwnerWeapon->GetOwner());
}

int32 UAmmoWeaponComponent::GetReserveAmmo() const
{
	if (UObject* Source = FindAmmoSource())
	{
		return IWeaponAmmoSourceInterface::Execute_CountAmmo(Source, AmmoType);
	}
	return MaxReserveAmmo == -1 ? -1 : CurrentReserveAmmo;
}

void UAmmoWeaponComponent::AddReserveAmmo(int32 Amount)
{
	if (Amount <= 0 || MaxReserveAmmo == -1)
	{
		return;
	}
	CurrentReserveAmmo = FMath::Clamp(CurrentReserveAmmo + Amount, 0, FMath::Max(MaxReserveAmmo, 0));
	Broadcast();
}

bool UAmmoWeaponComponent::CanReload()
{
	if (bIsReloading || CurrentMagazine >= MaxMagazineSize)
	{
		return false;
	}
	const int32 Reserve = GetReserveAmmo();
	return Reserve == -1 || Reserve > 0;
}

float UAmmoWeaponComponent::GetEffectiveReloadTime() const
{
	if (ReloadTime >= 0.f)
	{
		return ReloadTime;
	}
	return (OwnerWeapon && OwnerWeapon->WeaponData) ? FMath::Max(OwnerWeapon->WeaponData->ReloadTime, 0.f) : 0.f;
}

void UAmmoWeaponComponent::Reload()
{
	if (!CanReload())
	{
		return;
	}

	bIsReloading = true;
	if (ReloadSound && OwnerWeapon)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, OwnerWeapon->GetActorLocation());
	}
	OnReloadStarted.Broadcast();
	WeaponHitEvents::PublishState(OwnerWeapon, WeaponSystemTags::Event_Weapon_Reload, static_cast<float>(CurrentMagazine));

	const float Duration = GetEffectiveReloadTime() * (OwnerWeapon ? OwnerWeapon->GetHandlingReloadTime() : 1.f);
	UWorld* World = GetWorld();
	if (Duration > 0.f && World)
	{
		World->GetTimerManager().SetTimer(ReloadTimerHandle, this, &UAmmoWeaponComponent::CompleteReload, Duration, false);
	}
	else
	{
		CompleteReload();
	}
}

void UAmmoWeaponComponent::CancelReload()
{
	if (!bIsReloading)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}
	bIsReloading = false;
	OnReloadCancelled.Broadcast();
}

void UAmmoWeaponComponent::CompleteReload()
{
	bIsReloading = false;

	const int32 Needed = bLoadsOneByOne ? FMath::Min(1, MaxMagazineSize - CurrentMagazine) : MaxMagazineSize - CurrentMagazine;
	int32 Loaded = 0;
	if (UObject* Source = FindAmmoSource())
	{
		Loaded = IWeaponAmmoSourceInterface::Execute_TakeAmmo(Source, AmmoType, Needed);
	}
	else if (MaxReserveAmmo == -1)
	{
		Loaded = Needed;
	}
	else
	{
		Loaded = FMath::Min(Needed, CurrentReserveAmmo);
		CurrentReserveAmmo -= Loaded;
	}
	CurrentMagazine = FMath::Clamp(CurrentMagazine + FMath::Max(Loaded, 0), 0, MaxMagazineSize);

	UE_LOG(LogWeaponSystem, Verbose, TEXT("Reload complete: %d / %d (reserve %d)"), CurrentMagazine, MaxMagazineSize, GetReserveAmmo());
	Broadcast();
	if (bLoadsOneByOne && Loaded > 0 && GetEffectiveReloadTime() > 0.f && CanReload())
	{
		Reload(); // next round
		return;
	}
	OnReloadFinished.Broadcast();
}

float UAmmoWeaponComponent::GetResourcePercent() const
{
	return MaxMagazineSize > 0 ? static_cast<float>(CurrentMagazine) / static_cast<float>(MaxMagazineSize) : 0.f;
}

FString UAmmoWeaponComponent::GetAmmoDisplayText() const
{
	const int32 Reserve = GetReserveAmmo();
	return Reserve < 0
		? FString::Printf(TEXT("%d / -"), CurrentMagazine)
		: FString::Printf(TEXT("%d / %d"), CurrentMagazine, Reserve);
}

void UAmmoWeaponComponent::SetCurrentAmmo(int32 mCurrentAmmo)
{
	CurrentMagazine = FMath::Clamp(mCurrentAmmo, 0, MaxMagazineSize);
	Broadcast();
}
