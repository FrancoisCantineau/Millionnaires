#include "PlayerHUDStealthBridge.h"

#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "StealthComponent.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDStealthBridge"

void UPlayerHUDStealthBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UStealthComponent* Stealth = UStealthComponent::Find(&Pawn);
	if (!Stealth)
	{
		return;
	}
	if (Stealth->GetCarriedCount() > 0)
	{
		FHUDGauge Hands;
		Hands.Id = TEXT("Throwable");
		Hands.Label = Stealth->GetCarriedName();
		Hands.Value = FText::AsNumber(Stealth->GetCarriedCount());
		Hands.Ratio = 1.f;
		Hands.Side = EHUDSide::Gear;
		Hands.Order = 5;
		Hands.bQuiet = true;
		HUD.SetGauge(Hands);
	}

	const bool bHidden = Stealth->IsHidden();
	if (bHidden != bWasHidden)
	{
		bWasHidden = bHidden;
		if (bHidden)
		{
			FHUDNotice Notice;
			Notice.Id = TEXT("StealthHidden");
			Notice.Text = GameText::Get(TEXT("HUD.Stealth.Hidden"), LOCTEXT("Hidden", "Hidden. Hold your breath if something comes close. Interact to get out."));
			HUD.ShowNotice(Notice, 5.f);
		}
		else
		{
			HUD.HideNotice(TEXT("StealthHidden"));
		}
	}
	if (Stealth->IsHoldingBreath())
	{
		FHUDProgress Air;
		Air.Id = TEXT("Breath");
		Air.Label = GameText::Get(TEXT("HUD.Stealth.Breath"), LOCTEXT("Breath", "Breath held"));
		Air.Ratio = Stealth->GetBreath01();
		Air.Alert = Air.Ratio < 0.25f ? EHUDAlert::Critical : EHUDAlert::Normal;
		HUD.SetProgress(Air);
	}

	// Standing, the player does not hide: no gauge for it.
	if (!bHidden && !Stealth->IsCrouchedOrLower())
	{
		return;
	}
	FHUDGauge Seen;
	Seen.Id = TEXT("Exposure");
	Seen.Label = GameText::Get(TEXT("HUD.Stealth.Exposure"), LOCTEXT("Exposure", "Visible"));
	Seen.Ratio = Stealth->GetExposure01();
	Seen.Order = 10;
	Seen.WakeStep = 0.15f;
	if (Stealth->IsConcealed())
	{
		Seen.Value = GameText::Get(TEXT("HUD.Stealth.Exposure.Hidden"), LOCTEXT("ExposureHidden", "Hidden"));
	}
	else if (Seen.Ratio >= 0.6f)
	{
		Seen.Alert = EHUDAlert::Low;
	}
	HUD.SetGauge(Seen);

	FHUDGauge Heard;
	Heard.Id = TEXT("Noise");
	Heard.Label = GameText::Get(TEXT("HUD.Stealth.Noise"), LOCTEXT("Noise", "Noise"));
	Heard.Ratio = Stealth->GetNoise01();
	Heard.Order = 11;
	Heard.WakeStep = 0.15f;
	Heard.Alert = Heard.Ratio >= 0.4f ? EHUDAlert::Low : EHUDAlert::Normal;
	HUD.SetGauge(Heard);
}

#undef LOCTEXT_NAMESPACE
