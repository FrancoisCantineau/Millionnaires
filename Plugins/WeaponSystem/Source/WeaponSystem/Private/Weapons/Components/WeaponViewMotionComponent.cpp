#include "Weapons/Components/WeaponViewMotionComponent.h"

#include "Weapons/Components/Attack/ChargingAttackModeComponent.h"
#include "Weapons/Components/Resources/WeaponResourceComponentBase.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"
#include "Weapons/Data/WeaponData.h"
#include "Weapons/WeaponBase.h"

namespace WeaponViewMotionPrivate
{
	constexpr float ShakeSeconds = 0.3f;
	constexpr float KickReturnSpeed = 9.f;
	constexpr float ReloadSpeed = 7.f;
}

UWeaponViewMotionComponent::UWeaponViewMotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UWeaponViewMotionComponent::BeginPlay()
{
	Super::BeginPlay();
	Weapon = Cast<AWeaponBase>(GetOwner());
	if (!Weapon)
	{
		return;
	}
	Weapon->OnStrikeStarted.AddUniqueDynamic(this, &UWeaponViewMotionComponent::HandleStrikeStarted);
	Weapon->OnAttackPerformed.AddUniqueDynamic(this, &UWeaponViewMotionComponent::HandleAttack);
	if (UWeaponDurabilityComponent* Durability = Weapon->GetDurability())
	{
		Durability->OnJammed.AddUniqueDynamic(this, &UWeaponViewMotionComponent::HandleJammed);
	}
}

void UWeaponViewMotionComponent::SetRest(const FTransform& InRest)
{
	Rest = InRest;
	bHasRest = true;
	DrawLeft = DrawTime;
	Kick = 0.f;
	ReloadAlpha = 0.f;
	ShakeLeft = 0.f;
	SwingTime = -1.f;
	SetComponentTickEnabled(Strength > 0.f);
}

bool UWeaponViewMotionComponent::IsMelee() const
{
	return Weapon && Weapon->WeaponData && Weapon->WeaponData->WeaponType == EWeaponType::Melee;
}

void UWeaponViewMotionComponent::HandleStrikeStarted(float StrikeDelay)
{
	if (IsMelee())
	{
		SwingTime = 0.f;
		SwingDelay = FMath::Max(StrikeDelay, 0.05f);
	}
}

void UWeaponViewMotionComponent::HandleAttack()
{
	if (!IsMelee())
	{
		Kick = 1.f;
	}
}

void UWeaponViewMotionComponent::HandleJammed()
{
	ShakeLeft = WeaponViewMotionPrivate::ShakeSeconds;
}

void UWeaponViewMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Weapon || !bHasRest || Weapon->IsHidden())
	{
		return; // stowed: SetRest starts it again
	}
	using namespace WeaponViewMotionPrivate;

	FVector Move = FVector::ZeroVector;
	FRotator Turn = FRotator::ZeroRotator;

	// Drawn: comes up from below.
	DrawLeft = FMath::Max(0.f, DrawLeft - DeltaTime);
	const float Draw = DrawTime > 0.f ? FMath::InterpEaseIn(0.f, 1.f, DrawLeft / DrawTime, 2.f) : 0.f;
	Move.Z -= 22.f * Draw;
	Turn.Pitch -= 30.f * Draw;

	// Shot.
	Kick = FMath::FInterpTo(Kick, 0.f, DeltaTime, KickReturnSpeed);
	Move.X -= KickDistance * Kick;
	Turn.Pitch += KickPitch * Kick;

	// Strike: raised until the blow, across the view with it, then back.
	if (SwingTime >= 0.f)
	{
		SwingTime += DeltaTime;
		float Raise = 0.f;
		float Across = 0.f;
		if (SwingTime < SwingDelay)
		{
			Raise = FMath::InterpEaseOut(0.f, 1.f, SwingTime / SwingDelay, 2.f);
		}
		else
		{
			const float After = (SwingTime - SwingDelay) / FMath::Max(SwingRecovery, 0.05f);
			if (After >= 1.f)
			{
				SwingTime = -1.f;
			}
			else
			{
				Across = FMath::Sin(After * UE_PI);
				Raise = FMath::Max(0.f, 1.f - After * 6.f);
			}
		}
		Move += FVector(18.f * Across - 8.f * Raise, -26.f * Across + 6.f * Raise, 12.f * Raise - 6.f * Across);
		Turn += FRotator(35.f * Raise - 45.f * Across, -50.f * Across + 15.f * Raise, -30.f * Across);
	}

	// Held charge: pulled back.
	if (const UChargingAttackModeComponent* Charge = Weapon->FindComponentByClass<UChargingAttackModeComponent>())
	{
		const float Ratio = Charge->GetChargeRatio();
		Move += FVector(-10.f, 6.f, 8.f) * Ratio;
		Turn.Pitch += 25.f * Ratio;
	}

	// Reload and jam clearing: the weapon goes down and tilts.
	const UWeaponResourceComponentBase* Resource = Weapon->GetResourceComponent();
	const UWeaponDurabilityComponent* Durability = Weapon->GetDurability();
	const bool bBusy = (Resource && Resource->IsReloading()) || (Durability && Durability->IsClearingJam());
	ReloadAlpha = FMath::FInterpTo(ReloadAlpha, bBusy ? 1.f : 0.f, DeltaTime, ReloadSpeed);
	Move.Z -= 9.f * ReloadAlpha;
	Turn += FRotator(-18.f, 0.f, 25.f) * ReloadAlpha;

	if (ShakeLeft > 0.f)
	{
		ShakeLeft = FMath::Max(0.f, ShakeLeft - DeltaTime);
		Move.Y += FMath::Sin(ShakeLeft * 70.f) * 1.5f * (ShakeLeft / ShakeSeconds);
	}

	Move *= Strength;
	Turn *= Strength;
	// The movement is seen from the holder: applied after the rest placement.
	Weapon->SetActorRelativeTransform(Rest * FTransform(Turn, Move));
}
