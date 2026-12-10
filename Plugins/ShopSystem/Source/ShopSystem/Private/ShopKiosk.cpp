#include "ShopKiosk.h"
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

namespace
{
	/** The gripper holds items from above: it targets this far over them. */
	constexpr float GripOffset = 12.f;

	UStaticMeshComponent* MakeMesh(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Component = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(Parent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		if (Mesh)
		{
			Component->SetStaticMesh(Mesh);
		}
		return Component;
	}

	USceneComponent* MakeScene(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, const FVector& Location)
	{
		USceneComponent* Component = Owner->CreateDefaultSubobject<USceneComponent>(Name);
		Component->SetupAttachment(Parent);
		Component->SetRelativeLocation(Location);
		return Component;
	}

	FGameplayTag RuntimeTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound*/ false);
	}
}

AShopKiosk::AShopKiosk()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only while the arm moves

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// The cabinet and the glass come from the art (Blueprint child): no default mesh.
	CabinetMesh = MakeMesh(this, TEXT("CabinetMesh"), Root, nullptr);
	CabinetMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CabinetMesh->SetCollisionProfileName(TEXT("BlockAll"));

	GlassMesh = MakeMesh(this, TEXT("GlassMesh"), Root, nullptr);
	GlassMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GlassMesh->SetCollisionProfileName(TEXT("BlockAll"));
	GlassMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // aim through the glass

	ScreenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScreenText"));
	ScreenText->SetupAttachment(Root);
	ScreenText->SetRelativeLocation(FVector(30.f, 0.f, 215.f));
	ScreenText->SetHorizontalAlignment(EHTA_Center);
	ScreenText->SetWorldSize(7.f);
	ScreenText->SetTextRenderColor(FColor(120, 220, 255));

	DisplayOrigin = MakeScene(this, TEXT("DisplayOrigin"), Root, FVector(12.f, -48.f, 175.f));

	ArmBase = MakeScene(this, TEXT("ArmBase"), Root, FVector(-28.f, 0.f, 95.f));
	TurretPivot = MakeScene(this, TEXT("TurretPivot"), ArmBase, FVector::ZeroVector);
	TurretMesh = MakeMesh(this, TEXT("TurretMesh"), TurretPivot, CylinderMesh.Object);
	ShoulderPivot = MakeScene(this, TEXT("ShoulderPivot"), TurretPivot, FVector(0.f, 0.f, ShoulderHeight));
	UpperArmMesh = MakeMesh(this, TEXT("UpperArmMesh"), ShoulderPivot, CylinderMesh.Object);
	ElbowPivot = MakeScene(this, TEXT("ElbowPivot"), ShoulderPivot, FVector(UpperArmLength, 0.f, 0.f));
	ForearmMesh = MakeMesh(this, TEXT("ForearmMesh"), ElbowPivot, CylinderMesh.Object);
	GripperPivot = MakeScene(this, TEXT("GripperPivot"), ElbowPivot, FVector(ForearmLength, 0.f, 0.f));
	GripperMesh = MakeMesh(this, TEXT("GripperMesh"), GripperPivot, CubeMesh.Object);
	CarriedMesh = MakeMesh(this, TEXT("CarriedMesh"), GripperPivot, nullptr);
	CarriedMesh->SetRelativeLocation(FVector(GripOffset, 0.f, 0.f));
	CarriedMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // the gripper points down: keep the item upright
	CarriedMesh->SetVisibility(false);

	ArmRest = MakeScene(this, TEXT("ArmRest"), Root, FVector(-12.f, 0.f, 135.f));

	Hatch = CreateDefaultSubobject<UShopHatchComponent>(TEXT("Hatch"));
	Hatch->SetupAttachment(Root);
	Hatch->SetRelativeLocation(FVector(25.f, 0.f, 70.f));

	HatchItemMesh = MakeMesh(this, TEXT("HatchItemMesh"), Hatch, nullptr);
	HatchItemMesh->SetVisibility(false);

	ServoAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ServoAudio"));
	ServoAudio->SetupAttachment(GripperPivot);
	ServoAudio->bAutoActivate = false;

	if (SphereMesh.Succeeded())
	{
		// Joint knuckle on the elbow (purely visual).
		UStaticMeshComponent* Knuckle = MakeMesh(this, TEXT("ElbowKnuckle"), ElbowPivot, SphereMesh.Object);
		Knuckle->SetRelativeScale3D(FVector(0.12f));
	}

}

// --- Construction / layout --------------------------------------------------------------------

void AShopKiosk::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShoulderPivot->SetRelativeLocation(FVector(0.f, 0.f, ShoulderHeight));
	ElbowPivot->SetRelativeLocation(FVector(UpperArmLength, 0.f, 0.f));
	GripperPivot->SetRelativeLocation(FVector(ForearmLength, 0.f, 0.f));
	LayoutArmMeshes();
	// Show the arm at rest in the editor.
	SolveArm(ToArmSpace(ArmRest->GetComponentLocation()));
}

void AShopKiosk::LayoutArmMeshes()
{
	if (!bAutoLayoutArm)
	{
		return;
	}
	// Engine cylinder: 100 high along Z, 100 wide. Pitch -90 lays its axis along +X.
	const FRotator AlongX(-90.f, 0.f, 0.f);
	TurretMesh->SetRelativeLocationAndRotation(FVector(0.f, 0.f, ShoulderHeight * 0.5f), FRotator::ZeroRotator);
	TurretMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, ShoulderHeight / 100.f));

	UpperArmMesh->SetRelativeLocationAndRotation(FVector(UpperArmLength * 0.5f, 0.f, 0.f), AlongX);
	UpperArmMesh->SetRelativeScale3D(FVector(0.09f, 0.09f, UpperArmLength / 100.f));

	ForearmMesh->SetRelativeLocationAndRotation(FVector(ForearmLength * 0.5f, 0.f, 0.f), AlongX);
	ForearmMesh->SetRelativeScale3D(FVector(0.07f, 0.07f, ForearmLength / 100.f));

	GripperMesh->SetRelativeLocation(FVector(4.f, 0.f, 0.f));
	GripperMesh->SetRelativeScale3D(FVector(0.08f, 0.14f, 0.05f));
}

// --- Lifetime ---------------------------------------------------------------------------------

void AShopKiosk::BeginPlay()
{
	Super::BeginPlay();

	bScriptPowered = bStartPowered;
	BuildDisplay();
	LoadState();

	if (UShopSubsystem* Shops = GetShopSubsystem())
	{
		Shops->OnShopsRestored.AddDynamic(this, &AShopKiosk::HandleShopsRestored);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			TWeakObjectPtr<AShopKiosk> WeakThis(this);
			const FGameplayTag Started = RuntimeTag(TEXT("Event.Incident.Triggered"));
			const FGameplayTag Ended = RuntimeTag(TEXT("Event.Incident.Resolved"));
			if (Started.IsValid())
			{
				BusHandles.Emplace(Started, Bus->SubscribeNative(Started, this, [WeakThis](const FEventContext& Context)
				{
					if (AShopKiosk* Self = WeakThis.Get()) { Self->HandleIncident(Context, true); }
				}));
			}
			if (Ended.IsValid())
			{
				BusHandles.Emplace(Ended, Bus->SubscribeNative(Ended, this, [WeakThis](const FEventContext& Context)
				{
					if (AShopKiosk* Self = WeakThis.Get()) { Self->HandleIncident(Context, false); }
				}));
			}
		}
	}

	SolveArm(ToArmSpace(ArmRest->GetComponentLocation()));
	GripperLocal = ToArmSpace(ArmRest->GetComponentLocation());
	RefreshPower();
	GetWorldTimerManager().SetTimer(IdleLineTimer, this, &AShopKiosk::ShowIdleLine, FMath::FRandRange(12.f, 25.f), true, 1.f);
}

void AShopKiosk::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(IdleLineTimer);
	if (UShopSubsystem* Shops = GetShopSubsystem())
	{
		Shops->OnShopsRestored.RemoveDynamic(this, &AShopKiosk::HandleShopsRestored);
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
			{
				Bus->Unsubscribe(Pair.Key, Pair.Value);
			}
		}
	}
	BusHandles.Reset();
	Super::EndPlay(EndPlayReason);
}

UShopSubsystem* AShopKiosk::GetShopSubsystem() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UShopSubsystem>() : nullptr;
}

FName AShopKiosk::GetPersistentId() const
{
	return PersistentId.IsNone() ? FName(*UWorld::RemovePIEPrefix(GetPathName())) : PersistentId;
}

const FShopOffer* AShopKiosk::GetOffer(int32 OfferIndex) const
{
	return (Catalog && Catalog->Offers.IsValidIndex(OfferIndex) && Catalog->Offers[OfferIndex].Item) ? &Catalog->Offers[OfferIndex] : nullptr;
}

int32 AShopKiosk::GetStockLeft(int32 OfferIndex) const
{
	return StockLeft.IsValidIndex(OfferIndex) ? StockLeft[OfferIndex] : 0;
}

const AActor* AShopKiosk::GetLocalViewer() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

// --- Display ----------------------------------------------------------------------------------

void AShopKiosk::BuildDisplay()
{
	for (UShopSlotComponent* Box : SlotBoxes)
	{
		if (Box)
		{
			Box->DestroyComponent();
		}
	}
	for (UStaticMeshComponent* Mesh : SlotMeshes)
	{
		if (Mesh)
		{
			Mesh->DestroyComponent();
		}
	}
	SlotBoxes.Reset();
	SlotMeshes.Reset();

	if (!Catalog)
	{
		return;
	}
	const int32 SafeColumns = FMath::Max(1, Columns);
	for (int32 Index = 0; Index < Catalog->Offers.Num(); ++Index)
	{
		const FVector Location(0.f, (Index % SafeColumns) * SlotSpacing.X, -(Index / SafeColumns) * SlotSpacing.Y);

		UShopSlotComponent* Box = NewObject<UShopSlotComponent>(this, MakeUniqueObjectName(this, UShopSlotComponent::StaticClass(), *FString::Printf(TEXT("Slot_%d"), Index)));
		Box->SetupAttachment(DisplayOrigin);
		Box->SetRelativeLocation(Location);
		Box->SetBoxExtent(SlotExtent);
		Box->OfferIndex = Index;
		Box->RegisterComponent();
		SlotBoxes.Add(Box);

		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("SlotMesh_%d"), Index)));
		Mesh->SetupAttachment(Box);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->RegisterComponent();
		ShowItemOn(Mesh, Catalog->Offers[Index].Item);
		SlotMeshes.Add(Mesh);
	}
}

void AShopKiosk::ShowItemOn(UStaticMeshComponent* MeshComponent, const UItemDefinition* Item) const
{
	if (!MeshComponent)
	{
		return;
	}
	UStaticMesh* Mesh = Item ? Item->WorldMesh.LoadSynchronous() : nullptr;
	MeshComponent->SetStaticMesh(Mesh);
	MeshComponent->SetVisibility(Mesh != nullptr);
	if (!Mesh)
	{
		return;
	}
	// Fit the item in the slot box, centred.
	const FBoxSphereBounds Bounds = Mesh->GetBounds();
	const FVector Extent = Bounds.BoxExtent.ComponentMax(FVector(0.1f));
	const float Scale = FMath::Min(1.5f, FMath::Min3(SlotExtent.X / Extent.X, SlotExtent.Y / Extent.Y, SlotExtent.Z / Extent.Z));
	MeshComponent->SetRelativeScale3D(FVector(Scale));
	MeshComponent->SetRelativeLocation(-Bounds.Origin * Scale);
}

void AShopKiosk::RefreshSlotVisuals()
{
	for (int32 Index = 0; Index < SlotMeshes.Num(); ++Index)
	{
		const FShopOffer* Offer = GetOffer(Index);
		const bool bHasMesh = SlotMeshes[Index] && SlotMeshes[Index]->GetStaticMesh();
		if (SlotMeshes[Index])
		{
			SlotMeshes[Index]->SetVisibility(Offer && bHasMesh && GetStockLeft(Index) != 0);
		}
	}
	const bool bHatchFull = HasItemInHatch();
	if (bHatchFull)
	{
		ShowItemOn(HatchItemMesh, HatchItem);
	}
	else
	{
		HatchItemMesh->SetVisibility(false);
	}
}

// --- Buying -----------------------------------------------------------------------------------

void AShopKiosk::HandleSlotUsed(int32 OfferIndex, AActor* Interactor)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (ConfirmSeconds > 0.f && !(PendingOffer == OfferIndex && Now <= PendingUntil))
	{
		PendingOffer = OfferIndex;
		PendingUntil = Now + ConfirmSeconds;
		if (const FShopOffer* Offer = GetOffer(OfferIndex))
		{
			SetScreen(FText::Format(GameText::Get(TEXT("Shop.ScreenSelected"), LOCTEXT("ScreenSelected", "{0}: {1} cr")), Offer->Item->DisplayName, FText::AsNumber(Offer->Price)), FColor(255, 220, 120));
		}
		return;
	}
	PendingOffer = INDEX_NONE;
	Purchase(OfferIndex, Interactor);
}

bool AShopKiosk::Purchase(int32 OfferIndex, AActor* Buyer)
{
	const FShopOffer* Offer = GetOffer(OfferIndex);
	FText Refusal;
	if (!bPowered)
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseNoPower"), LOCTEXT("RefuseNoPower", "OUT OF ORDER"));
	}
	else if (!Offer || !Buyer)
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseInvalid"), LOCTEXT("RefuseInvalid", "ERROR"));
	}
	else if (IsBusy())
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseBusy"), LOCTEXT("RefuseBusy", "Please wait"));
	}
	else if (GetStockLeft(OfferIndex) == 0)
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseStock"), LOCTEXT("RefuseStock", "Sold out"));
	}
	else if (HasItemInHatch())
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseHatch"), LOCTEXT("RefuseHatch", "Please take your item"));
	}
	else if (!UWalletLibrary::Spend(Buyer, Offer->Price, Catalog->CurrencyTag, Catalog->CurrencyItem))
	{
		Refusal = GameText::Get(TEXT("Shop.RefuseMoney"), LOCTEXT("RefuseMoney", "Insufficient credits"));
	}

	if (!Refusal.IsEmpty())
	{
		if (DenySound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DenySound, GetActorLocation());
		}
		SetScreen(Refusal, FColor(255, 70, 50));
		return false;
	}

	if (StockLeft.IsValidIndex(OfferIndex) && StockLeft[OfferIndex] > 0)
	{
		--StockLeft[OfferIndex];
	}
	ActiveOffer = OfferIndex;
	ActiveBuyer = Buyer;
	SaveState(); // paid: the item is owed even if the game is saved mid-delivery

	if (AcceptSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AcceptSound, GetActorLocation());
	}
	SetScreen(GameText::Get(TEXT("Shop.ScreenDelivering"), LOCTEXT("ScreenDelivering", "Dispensing...")), FColor(120, 220, 255));

	State = EShopKioskState::ToSlot;
	StartLeg(ToArmSpace(SlotBoxes.IsValidIndex(OfferIndex) && SlotBoxes[OfferIndex]
		? SlotBoxes[OfferIndex]->GetComponentLocation()
		: DisplayOrigin->GetComponentLocation()) + FVector(0.f, 0.f, GripOffset));
	if (ServoLoopSound)
	{
		ServoAudio->SetSound(ServoLoopSound);
		ServoAudio->Play();
	}
	SetActorTickEnabled(true);
	return true;
}

int32 AShopKiosk::TakeFromHatch(AActor* Taker)
{
	if (!Taker || !HasItemInHatch())
	{
		return 0;
	}
	const int32 Given = UInventoryFunctionLibrary::AddItemToActor(Taker, HatchItem, HatchQuantity);
	HatchQuantity -= Given;
	if (HatchQuantity <= 0)
	{
		HatchItem = nullptr;
		HatchQuantity = 0;
	}
	RefreshSlotVisuals();
	SaveState();
	return Given;
}

int32 AShopKiosk::GetSellValue(const AActor* Seller) const
{
	if (!Seller || !Catalog || !Catalog->bBuysItems || !Catalog->CurrencyItem)
	{
		return 0;
	}
	FGameplayTagContainer Categories = Catalog->SellCategories;
	if (Categories.IsEmpty())
	{
		Categories.AddTag(ShopTags::Item_Valuable);
	}
	int32 Value = 0;
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Seller))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->CanBeSold() && Slot.ItemDef->Categories.HasAny(Categories))
			{
				Value += FMath::RoundToInt(Slot.ItemDef->SellPrice * Catalog->SellMultiplier) * Slot.Quantity;
			}
		}
	}
	return Value;
}

int32 AShopKiosk::SellItems(AActor* Seller)
{
	if (!bPowered || GetSellValue(Seller) <= 0)
	{
		return 0;
	}
	FGameplayTagContainer Categories = Catalog->SellCategories;
	if (Categories.IsEmpty())
	{
		Categories.AddTag(ShopTags::Item_Valuable);
	}

	int32 Earned = 0;
	for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Seller))
	{
		const TArray<FInventorySlot> Slots = Inventory->GetSlots();
		for (const FInventorySlot& Slot : Slots)
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->CanBeSold() && Slot.ItemDef->Categories.HasAny(Categories))
			{
				const int32 Removed = Inventory->RemoveItem(Slot.ItemDef, Slot.Quantity);
				Earned += FMath::RoundToInt(Slot.ItemDef->SellPrice * Catalog->SellMultiplier) * Removed;
			}
		}
	}
	const int32 Paid = UWalletLibrary::Give(Seller, Earned, Catalog->CurrencyItem);
	if (AcceptSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AcceptSound, GetActorLocation());
	}
	SetScreen(FText::Format(GameText::Get(TEXT("Shop.ScreenSold"), LOCTEXT("ScreenSold", "+{0} cr. Thank you.")), FText::AsNumber(Paid)), FColor(120, 255, 150));
	Publish(ShopTags::Event_Shop_Sold, Seller, nullptr);
	return Paid;
}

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
			CarriedMesh->SetRelativeLocation(FVector(GripOffset, 0.f, 0.f));
		}
		RefreshSlotVisuals(); // the last unit leaves the shelf
		break;

	case EShopKioskState::Grabbing:
		State = EShopKioskState::ToHatch;
		StartLeg(ToArmSpace(Hatch->GetComponentLocation()) + FVector(0.f, 0.f, GripOffset));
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
	const FGameplayTag PowerSystem = RuntimeTag(TEXT("Incident.AffectsSystem.Power"));
	if (!PowerZone.IsValid() || (PowerSystem.IsValid() && !Context.AdditionalTags.HasTag(PowerSystem)))
	{
		return;
	}
	const FGameplayTag ZoneRoot = RuntimeTag(TEXT("Zone"));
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
