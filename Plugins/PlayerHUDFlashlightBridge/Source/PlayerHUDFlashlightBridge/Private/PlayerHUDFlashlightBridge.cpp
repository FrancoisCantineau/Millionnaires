#include "PlayerHUDFlashlightBridge.h"

#include "FlashlightEquipmentComponent.h"
#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDFlashlightBridge"

void UPlayerHUDFlashlightBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UFlashlightEquipmentComponent* Lamp = Pawn.FindComponentByClass<UFlashlightEquipmentComponent>();
	if (!Lamp || !Lamp->IsFlashlightEquipped())
	{
		return;
	}
	const float Percent = Lamp->GetBatteryPercentage();
	FHUDGauge Gauge;
	Gauge.Id = TEXT("Flashlight");
	Gauge.Label = GameText::Get(TEXT("HUD.Flashlight"), LOCTEXT("Flashlight", "Flashlight"));
	Gauge.Ratio = Percent / 100.f;
	Gauge.Side = EHUDSide::Gear;
	Gauge.WakeStep = 0.25f;
	Gauge.bActive = Lamp->IsOn();
	Gauge.bQuiet = !Lamp->IsOn();
	if (Percent <= 0.f)
	{
		Gauge.Alert = EHUDAlert::Critical;
		Gauge.Value = GameText::Get(TEXT("HUD.Flashlight.Empty"), LOCTEXT("Empty", "Empty"));
	}
	else if (Percent <= FMath::Max(Lamp->LowBatteryFlickerThreshold, 10.f))
	{
		// When the light itself starts to stutter.
		Gauge.Alert = EHUDAlert::Low;
		Gauge.Value = GameText::Get(TEXT("HUD.Flashlight.Low"), LOCTEXT("Low", "Weak"));
	}
	else if (Lamp->IsOn() && Lamp->IsDimmed())
	{
		Gauge.Value = GameText::Get(TEXT("HUD.Flashlight.Dimmed"), LOCTEXT("Dimmed", "Dimmed"));
	}
	if (Lamp->IsCranking())
	{
		Gauge.bActive = true;
		Gauge.Alert = EHUDAlert::Low;
		Gauge.Value = GameText::Get(TEXT("HUD.Flashlight.Crank"), LOCTEXT("Crank", "Cranking"));
	}
	HUD.SetGauge(Gauge);
}

#undef LOCTEXT_NAMESPACE
