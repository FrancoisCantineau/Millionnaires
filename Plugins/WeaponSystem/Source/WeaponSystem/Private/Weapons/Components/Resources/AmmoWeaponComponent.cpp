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

	const float Duration = GetEffectiveReloadTime();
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

	const int32 Needed = MaxMagazineSize - CurrentMagazine;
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
