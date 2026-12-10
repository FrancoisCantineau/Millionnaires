// AShopKiosk: arm, screen, prompts, power, save.
#include "ShopKiosk.h"
#include "ShopKioskPrivate.h"
#include "Text/GameTextSettings.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "ShopInteractionComponents.h"
#include "ShopSubsystem.h"
#include "ShopTags.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "WalletLibrary.h"

#define LOCTEXT_NAMESPACE "ShopKiosk"

// --- Arm --------------------------------------------------------------------------------------

FVector AShopKiosk::ToArmSpace(const FVector& World) const
{
	return ArmBase->GetComponentTransform().InverseTransformPosition(World);
}

void AShopKiosk::StartLeg(const FVector& ToLocal)
{
	LegStart = GripperLocal;
	LegEnd = ToLocal;
	LegControl = (LegStart + LegEnd) * 0.5f + FVector(0.f, 0.f, LiftHeight);
	LegDuration = FMath::Max(0.3f, (FVector::Dist(LegStart, LegControl) + FVector::Dist(LegControl, LegEnd)) / ArmSpeed);
	LegElapsed = 0.f;
	PauseLeft = 0.f;
}

void AShopKiosk::SolveArm(const FVector& TargetLocal)
{
	const float L1 = UpperArmLength;
	const float L2 = ForearmLength;

	const float YawDeg = FMath::RadiansToDegrees(FMath::Atan2(TargetLocal.Y, TargetLocal.X));
	const float Planar = FVector2D(TargetLocal.X, TargetLocal.Y).Size();
	const float Height = TargetLocal.Z - ShoulderHeight;

	const float Reach = FMath::Clamp(FMath::Sqrt(Planar * Planar + Height * Height), FMath::Abs(L1 - L2) + 1.f, L1 + L2 - 0.5f);
	const float ToTarget = FMath::Atan2(Height, Planar);
	const float ShoulderInner = FMath::Acos(FMath::Clamp((L1 * L1 + Reach * Reach - L2 * L2) / (2.f * L1 * Reach), -1.f, 1.f));
	const float ElbowInner = FMath::Acos(FMath::Clamp((L1 * L1 + L2 * L2 - Reach * Reach) / (2.f * L1 * L2), -1.f, 1.f));

	// Elbow up: the shoulder lifts above the target line, the elbow bends down towards it.
	const float ShoulderPitch = FMath::RadiansToDegrees(ToTarget + ShoulderInner);
	const float Bend = FMath::RadiansToDegrees(PI - ElbowInner);

	TurretPivot->SetRelativeRotation(FRotator(0.f, YawDeg, 0.f));
	ShoulderPivot->SetRelativeRotation(FRotator(ShoulderPitch, 0.f, 0.f));
	ElbowPivot->SetRelativeRotation(FRotator(-Bend, 0.f, 0.f));
	// The gripper always points straight down.
	GripperPivot->SetRelativeRotation(FRotator(-(ShoulderPitch - Bend) - 90.f, 0.f, 0.f));
}

void AShopKiosk::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bPowered)
	{
		return; // frozen where the power left it
	}

	if (PauseLeft > 0.f)
	{
		PauseLeft -= DeltaSeconds;
		if (PauseLeft <= 0.f)
		{
			AdvanceState();
		}
		return;
	}

	switch (State)
	{
	case EShopKioskState::ToSlot:
	case EShopKioskState::ToHatch:
	case EShopKioskState::ToRest:
	{
		LegElapsed += DeltaSeconds;
		const float Alpha = FMath::Clamp(LegElapsed / LegDuration, 0.f, 1.f);
		const float T = FMath::SmoothStep(0.f, 1.f, Alpha);
		const float U = 1.f - T;
		GripperLocal = U * U * LegStart + 2.f * U * T * LegControl + T * T * LegEnd;
		const FVector Shake = Tremor > 0.f ? FMath::VRand() * FMath::FRandRange(0.f, Tremor) : FVector::ZeroVector;
		SolveArm(GripperLocal + Shake);
		if (Alpha >= 1.f)
		{
			AdvanceState();
		}
		break;
	}
	default:
		break;
	}
}

void AShopKiosk::AdvanceState()
{
	const FShopOffer* Offer = GetOffer(ActiveOffer);
	switch (State)
	{
	case EShopKioskState::ToSlot:
		State = EShopKioskState::Grabbing;
		PauseLeft = GrabSeconds;
		if (GrabSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, GrabSound, GripperPivot->GetComponentLocation());
		}
		if (Offer)
		{
			ShowItemOn(CarriedMesh, Offer->Item);
			CarriedMesh->SetRelativeLocation(FVector(ShopKioskPrivate::GripOffset, 0.f, 0.f));
		}
		RefreshSlotVisuals(); // the last unit leaves the shelf
		break;

	case EShopKioskState::Grabbing:
		State = EShopKioskState::ToHatch;
		StartLeg(ToArmSpace(Hatch->GetComponentLocation()) + FVector(0.f, 0.f, ShopKioskPrivate::GripOffset));
		break;

	case EShopKioskState::ToHatch:
		State = EShopKioskState::Releasing;
		PauseLeft = GrabSeconds * 0.6f;
		CarriedMesh->SetVisibility(false);
		if (DropSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DropSound, Hatch->GetComponentLocation());
		}
		if (Offer)
		{
			HatchItem = Offer->Item;
			HatchQuantity = Offer->Quantity;
			OnPurchased.Broadcast(this, Offer->Item, ActiveBuyer.Get());
			Publish(ShopTags::Event_Shop_Purchased, ActiveBuyer.Get(), Offer->Item);
		}
		ActiveOffer = INDEX_NONE;
		RefreshSlotVisuals();
		SaveState();
		SetScreen(GameText::Get(TEXT("Shop.ScreenReady"), LOCTEXT("ScreenReady", "Your item is ready")), FColor(120, 255, 150));
		break;

	case EShopKioskState::Releasing:
		State = EShopKioskState::ToRest;
		StartLeg(ToArmSpace(ArmRest->GetComponentLocation()));
		break;

	case EShopKioskState::ToRest:
	default:
		State = EShopKioskState::Idle;
		ServoAudio->Stop();
		SetActorTickEnabled(false);
		break;
	}
}

// --- Screen -----------------------------------------------------------------------------------

void AShopKiosk::SetScreen(const FText& Text, const FColor& Color)
{
	ScreenText->SetText(Text);
	ScreenText->SetTextRenderColor(Color);
}

TArray<FText> AShopKiosk::GetIdleLines() const
{
	if (IdleLines.Num() > 0)
	{
		return IdleLines;
	}
	TArray<FText> Lines = GameText::GetAll(TEXT("Shop.IdleLine."));
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Idle1", "Welcome"));
		Lines.Add(LOCTEXT("Idle2", "Thank you for your visit"));
	}
	return Lines;
}

FText AShopKiosk::GetKioskDisplayName() const
{
	return KioskName.IsEmpty() ? GameText::Get(TEXT("Shop.DefaultKioskName"), LOCTEXT("DefaultName", "Vending machine")) : KioskName;
}

void AShopKiosk::ShowIdleLine()
{
	if (!bPowered || IsBusy())
	{
		return;
	}
	const TArray<FText> Lines = GetIdleLines();
	if (Lines.Num() > 0)
	{
		SetScreen(Lines[FMath::RandRange(0, Lines.Num() - 1)], FColor(120, 220, 255));
	}
}

// --- Prompts ----------------------------------------------------------------------------------

FText AShopKiosk::GetSlotPrompt(int32 OfferIndex) const
{
	const FShopOffer* Offer = GetOffer(OfferIndex);
	if (!Offer)
	{
		return FText::GetEmpty();
	}
	const FText Name = Offer->Item->DisplayName;
	const FText Price = FText::AsNumber(Offer->Price);
	if (!bPowered)
	{
		return FText::Format(GameText::Get(TEXT("Shop.SlotNoPower"), LOCTEXT("SlotNoPower", "{0} (out of order)")), Name);
	}
	const int32 Stock = GetStockLeft(OfferIndex);
	if (Stock == 0)
	{
		return FText::Format(GameText::Get(TEXT("Shop.SlotEmpty"), LOCTEXT("SlotEmpty", "{0}: sold out")), Name);
	}
	if (IsBusy())
	{
		return FText::Format(GameText::Get(TEXT("Shop.SlotBusy"), LOCTEXT("SlotBusy", "{0}: {1} cr (dispenser busy)")), Name, Price);
	}
	if (HasItemInHatch())
	{
		return GameText::Get(TEXT("Shop.SlotHatchFull"), LOCTEXT("SlotHatchFull", "Take your item first"));
	}
	if (PendingOffer == OfferIndex && GetWorld() && GetWorld()->GetTimeSeconds() <= PendingUntil)
	{
		return FText::Format(GameText::Get(TEXT("Shop.SlotConfirm"), LOCTEXT("SlotConfirm", "Confirm purchase: {0} for {1} cr")), Name, Price);
	}
	const int32 Balance = UWalletLibrary::GetBalance(GetLocalViewer(), Catalog->CurrencyTag);
	const FText StockText = Stock > 0 ? FText::Format(GameText::Get(TEXT("Shop.SlotStock"), LOCTEXT("SlotStock", " [{0} in stock]")), FText::AsNumber(Stock)) : FText::GetEmpty();
	return FText::Format(GameText::Get(TEXT("Shop.SlotBuy"), LOCTEXT("SlotBuy", "Buy {0}: {1} cr{2} (balance {3} cr)")), Name, Price, StockText, FText::AsNumber(Balance));
}

FText AShopKiosk::GetHatchPrompt() const
{
	if (!HasItemInHatch())
	{
		return FText::GetEmpty();
	}
	return HatchQuantity > 1
		? FText::Format(GameText::Get(TEXT("Shop.HatchTakeMany"), LOCTEXT("HatchTakeMany", "Take {0} x{1}")), HatchItem->DisplayName, FText::AsNumber(HatchQuantity))
		: FText::Format(GameText::Get(TEXT("Shop.HatchTake"), LOCTEXT("HatchTake", "Take {0}")), HatchItem->DisplayName);
}

void AShopKiosk::Interact_Implementation(AActor* Interactor)
{
	if (SellItems(Interactor) <= 0)
	{
		ShowIdleLine();
	}
}

FText AShopKiosk::GetInteractionDisplayName_Implementation() const
{
	if (!bPowered)
	{
		return FText::Format(GameText::Get(TEXT("Shop.BodyNoPower"), LOCTEXT("BodyNoPower", "{0} (out of order)")), GetKioskDisplayName());
	}
	const int32 SellValue = GetSellValue(GetLocalViewer());
	if (SellValue > 0)
	{
		return FText::Format(GameText::Get(TEXT("Shop.BodySell"), LOCTEXT("BodySell", "Sell your valuables (+{0} cr)")), FText::AsNumber(SellValue));
	}
	const int32 Balance = UWalletLibrary::GetBalance(GetLocalViewer(), Catalog ? Catalog->CurrencyTag : FGameplayTag());
	return FText::Format(GameText::Get(TEXT("Shop.BodyBalance"), LOCTEXT("BodyBalance", "{0}: balance {1} cr")), GetKioskDisplayName(), FText::AsNumber(Balance));
}

// --- Power ------------------------------------------------------------------------------------

void AShopKiosk::SetPowered(bool bNewPowered)
{
	bScriptPowered = bNewPowered;
	RefreshPower();
}

void AShopKiosk::HandleIncident(const FEventContext& Context, bool bStarted)
{
	const FGameplayTag PowerSystem = ShopKioskPrivate::RuntimeTag(TEXT("Incident.AffectsSystem.Power"));
	if (!PowerZone.IsValid() || (PowerSystem.IsValid() && !Context.AdditionalTags.HasTag(PowerSystem)))
	{
		return;
	}
	const FGameplayTag ZoneRoot = ShopKioskPrivate::RuntimeTag(TEXT("Zone"));
	FGameplayTag IncidentZone;
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		if (ZoneRoot.IsValid() && Tag.MatchesTag(ZoneRoot))
		{
			IncidentZone = Tag;
			break;
		}
	}
	// No zone = ship-wide; otherwise the cut must cover our zone (hierarchical).
	if (IncidentZone.IsValid() && !PowerZone.MatchesTag(IncidentZone))
	{
		return;
	}
	const FGameplayTag Key = IncidentZone.IsValid() ? IncidentZone : ZoneRoot;
	int32& Count = CutZones.FindOrAdd(Key);
	Count = FMath::Max(0, Count + (bStarted ? 1 : -1));
	if (Count == 0)
	{
		CutZones.Remove(Key);
	}
	bCutByIncident = CutZones.Num() > 0;
	RefreshPower();
}

void AShopKiosk::RefreshPower()
{
	const bool bNew = bScriptPowered && !bCutByIncident;
	const bool bChanged = bNew != bPowered;
	bPowered = bNew;

	ScreenText->SetVisibility(bPowered);
	if (bPowered)
	{
		if (IsBusy() && ServoLoopSound && !ServoAudio->IsPlaying())
		{
			ServoAudio->Play();
		}
		if (bChanged)
		{
			ShowIdleLine();
		}
	}
	else
	{
		ServoAudio->Stop();
		PendingOffer = INDEX_NONE;
	}
}

// --- Save -------------------------------------------------------------------------------------

void AShopKiosk::SaveState()
{
	UShopSubsystem* Shops = GetShopSubsystem();
	if (!Shops)
	{
		return;
	}
	FShopKioskState Saved;
	Saved.StockLeft = StockLeft;
	// A paid item still travelling in the arm is saved as already in the hatch.
	const FShopOffer* InTransit = GetOffer(ActiveOffer);
	if (HasItemInHatch())
	{
		Saved.HatchItem = FSoftObjectPath(HatchItem.Get());
		Saved.HatchQuantity = HatchQuantity;
	}
	else if (InTransit)
	{
		Saved.HatchItem = FSoftObjectPath(InTransit->Item.Get());
		Saved.HatchQuantity = InTransit->Quantity;
	}
	Shops->StoreKiosk(GetPersistentId(), Saved);
}

void AShopKiosk::LoadState()
{
	StockLeft.Reset();
	if (Catalog)
	{
		for (const FShopOffer& Offer : Catalog->Offers)
		{
			StockLeft.Add(Offer.Stock);
		}
	}
	HatchItem = nullptr;
	HatchQuantity = 0;

	FShopKioskState Saved;
	UShopSubsystem* Shops = GetShopSubsystem();
	if (Shops && Shops->FindKiosk(GetPersistentId(), Saved))
	{
		if (Saved.StockLeft.Num() == StockLeft.Num())
		{
			StockLeft = Saved.StockLeft;
		}
		HatchItem = Cast<UItemDefinition>(Saved.HatchItem.TryLoad());
		HatchQuantity = HatchItem ? Saved.HatchQuantity : 0;
	}
	RefreshSlotVisuals();
}

void AShopKiosk::HandleShopsRestored()
{
	LoadState();
}

void AShopKiosk::Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload)
{
	UGameInstance* GI = GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, this, Who);
	Context.Payload = Payload;
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
