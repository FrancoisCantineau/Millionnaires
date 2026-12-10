#include "Weapons/Components/WeaponDurabilityComponent.h"

#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

UWeaponDurabilityComponent::UWeaponDurabilityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponDurabilityComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentDurability = FMath::Clamp(CurrentDurability, 0.f, MaxDurability);
}

void UWeaponDurabilityComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ClearJamTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UWeaponDurabilityComponent::TryUse()
{
	if (IsBroken())
	{
		PlaySoundAtOwner(BrokenSound);
		return false;
	}

	if (bJammed)
	{
		PlaySoundAtOwner(JammedClickSound ? JammedClickSound.Get() : JamSound.Get());
		return false;
	}

	const float Percent = GetDurabilityPercent();
	if (JamThreshold > 0.f && Percent < JamThreshold && MaxJamChance > 0.f)
	{
		// 0 at the threshold, MaxJamChance near 0 durability.
		const float JamChance = MaxJamChance * (1.f - Percent / JamThreshold);
		if (FMath::FRand() < JamChance)
		{
			bJammed = true;
			PlaySoundAtOwner(JamSound);
			OnJammed.Broadcast();
			return false;
		}
	}

	Wear(WearPerAttack);
	return true;
}

void UWeaponDurabilityComponent::Wear(float Amount)
{
	if (Amount <= 0.f || IsBroken())
	{
		return;
	}
	SetDurability(CurrentDurability - Amount);
}

void UWeaponDurabilityComponent::Repair(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	SetDurability(CurrentDurability + Amount);
}

void UWeaponDurabilityComponent::SetDurability(float NewDurability)
{
	const bool bWasBroken = IsBroken();
	const float Clamped = FMath::Clamp(NewDurability, 0.f, MaxDurability);
	if (FMath::IsNearlyEqual(Clamped, CurrentDurability))
	{
		return;
	}

	CurrentDurability = Clamped;
	OnDurabilityChanged.Broadcast(CurrentDurability, MaxDurability);

	if (!bWasBroken && IsBroken())
	{
		OnBroken.Broadcast();
	}
}

EWeaponCondition UWeaponDurabilityComponent::GetCondition() const
{
	const float Percent = GetDurabilityPercent();
	if (Percent <= 0.f)
	{
		return EWeaponCondition::Broken;
	}
	if (Percent < JamThreshold)
	{
		return EWeaponCondition::Damaged;
	}
	if (Percent < 0.7f)
	{
		return EWeaponCondition::Worn;
	}
	return EWeaponCondition::Good;
}

void UWeaponDurabilityComponent::PlaySoundAtOwner(USoundBase* Sound) const
{
	if (Sound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetOwner()->GetActorLocation());
	}
}

bool UWeaponDurabilityComponent::ClearJam()
{
	if (!bJammed || bClearingJam)
	{
		return false;
	}

	bClearingJam = true;
	UWorld* World = GetWorld();
	if (JamClearTime > 0.f && World)
	{
		World->GetTimerManager().SetTimer(ClearJamTimer, this, &UWeaponDurabilityComponent::FinishClearingJam, JamClearTime, false);
	}
	else
	{
		FinishClearingJam();
	}
	return true;
}

void UWeaponDurabilityComponent::FinishClearingJam()
{
	bClearingJam = false;
	bJammed = false;
	OnJamCleared.Broadcast();
}

float UWeaponDurabilityComponent::GetSpreadMultiplier() const
{
	return FMath::Lerp(FMath::Max(MaxSpreadMultiplier, 1.f), 1.f, FMath::Clamp(GetDurabilityPercent(), 0.f, 1.f));
}
