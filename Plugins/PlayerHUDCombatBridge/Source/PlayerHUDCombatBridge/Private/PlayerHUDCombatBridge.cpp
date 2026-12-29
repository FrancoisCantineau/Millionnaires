#include "PlayerHUDCombatBridge.h"

#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDCombatBridge"

namespace PlayerHUDCombatPrivate
{
	static const FName DeadSource(TEXT("Dead"));
	constexpr float WoundedRatio = 0.5f;
	/** Same as CombatCore's State.Health.Low. */
	constexpr float CriticalRatio = 0.3f;
}

void UPlayerHUDCombatBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	float Current = 0.f;
	float Max = 0.f;
	if (!UHealthLibrary::GetHealth(&Pawn, Current, Max) || Max <= 0.f)
	{
		HUD.SetHidden(PlayerHUDCombatPrivate::DeadSource, false);
		LastPawn.Reset();
		return; // this body cannot be hurt
	}

	const float Ratio = FMath::Clamp(Current / Max, 0.f, 1.f);
	if (LastPawn.Get() == &Pawn && Ratio < LastRatio - 0.005f)
	{
		HUD.NotifyHurt(LastRatio - Ratio);
	}
	LastPawn = &Pawn;
	// A slow bleed adds up until it is worth a flash.
	if (Ratio > LastRatio || Ratio < LastRatio - 0.005f)
	{
		LastRatio = Ratio;
	}
	HUD.SetHidden(PlayerHUDCombatPrivate::DeadSource, Ratio <= 0.f);

	FHUDGauge Gauge;
	Gauge.Id = TEXT("Health");
	Gauge.Label = GameText::Get(TEXT("HUD.Health"), LOCTEXT("Health", "Health"));
	Gauge.Ratio = Ratio;
	if (Ratio <= PlayerHUDCombatPrivate::CriticalRatio)
	{
		Gauge.Alert = EHUDAlert::Critical;
		Gauge.Value = GameText::Get(TEXT("HUD.Health.Critical"), LOCTEXT("Critical", "Critical"));
	}
	else if (Ratio <= PlayerHUDCombatPrivate::WoundedRatio)
	{
		Gauge.Alert = EHUDAlert::Low;
		Gauge.bQuiet = true;
		Gauge.Value = GameText::Get(TEXT("HUD.Health.Wounded"), LOCTEXT("Wounded", "Wounded"));
	}
	HUD.SetGauge(Gauge);
}

#undef LOCTEXT_NAMESPACE
