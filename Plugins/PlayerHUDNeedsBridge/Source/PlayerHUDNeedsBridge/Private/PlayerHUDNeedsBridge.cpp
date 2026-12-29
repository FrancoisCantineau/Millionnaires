#include "PlayerHUDNeedsBridge.h"

#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "NeedComponent.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

namespace PlayerHUDNeedsPrivate
{
	constexpr float CriticalRatio = 0.2f;

	/** Need.Hunger.Starving -> Starving. */
	static FString Leaf(const FGameplayTag& Tag)
	{
		const FString Full = Tag.ToString();
		int32 Dot = INDEX_NONE;
		return Full.FindLastChar(TEXT('.'), Dot) ? Full.Mid(Dot + 1) : Full;
	}
}

void UPlayerHUDNeedsBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	TInlineComponentArray<UNeedComponent*> Needs(&Pawn);
	int32 Order = 10;
	for (const UNeedComponent* Need : Needs)
	{
		if (!Need || !Need->NeedTag.IsValid())
		{
			continue;
		}
		const FString Id = PlayerHUDNeedsPrivate::Leaf(Need->NeedTag);
		FHUDGauge Gauge;
		Gauge.Id = FName(*Id);
		Gauge.Label = GameText::Get(FName(*(TEXT("HUD.Need.") + Id)), Need->DisplayName);
		Gauge.Ratio = Need->GetRatio();
		Gauge.WakeStep = 0.1f;
		Gauge.Order = Order++;
		const FGameplayTag Stage = Need->GetStage();
		if (Stage.IsValid())
		{
			Gauge.Value = GameText::Get(FName(*(TEXT("HUD.NeedStage.") + PlayerHUDNeedsPrivate::Leaf(Stage))), Need->GetStageDisplayName());
			Gauge.Alert = EHUDAlert::Low;
			Gauge.bQuiet = true;
		}
		if (Gauge.Ratio <= PlayerHUDNeedsPrivate::CriticalRatio)
		{
			Gauge.Alert = EHUDAlert::Critical;
			Gauge.bQuiet = false;
		}
		HUD.SetGauge(Gauge);
	}
}
