#include "PlayerHUDRepairBridge.h"

#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDRepairBridge"

void UPlayerHUDRepairBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const URepairPointsSubsystem* Repairs = URepairPointsSubsystem::Get(&Pawn);
	if (!Repairs)
	{
		return;
	}
	const URepairPointComponent* Working = nullptr;
	const URepairPointComponent* Holding = nullptr;
	for (const URepairPointComponent* Point : Repairs->GetPoints())
	{
		if (Point->IsRepairing())
		{
			// Somebody else may be repairing elsewhere: only the one within the player's reach.
			if (FVector::Dist(Point->GetComponentLocation(), Pawn.GetActorLocation()) <= Point->Reach + 150.f)
			{
				Working = Point;
			}
		}
		else if (Point->IsHeld() && (!Holding || Point->GetHoldLeft() < Holding->GetHoldLeft()))
		{
			Holding = Point; // the first that will slip
		}
	}

	// The work in hand is the last one set: it is the one shown.
	if (Holding && Holding->HoldSeconds > 0.f)
	{
		FHUDProgress Hold;
		Hold.Id = TEXT("RepairHold");
		Hold.Label = GameText::Get(TEXT("HUD.Repair.Holding"), LOCTEXT("Holding", "It holds, not for long"));
		Hold.Ratio = Holding->GetHoldLeft() / Holding->HoldSeconds;
		Hold.Alert = Hold.Ratio < 0.35f ? EHUDAlert::Critical : EHUDAlert::Low;
		HUD.SetProgress(Hold);
	}
	if (Working)
	{
		FHUDProgress Work;
		Work.Id = TEXT("Repair");
		Work.Label = GameText::Get(TEXT("HUD.Repair.Working"), LOCTEXT("Working", "Repairing"));
		Work.Ratio = Working->GetProgress01();
		HUD.SetProgress(Work);
	}
}

#undef LOCTEXT_NAMESPACE
