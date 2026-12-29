// AShopKiosk: construction, display, buying.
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
	CabinetMesh = ShopKioskPrivate::MakeMesh(this, TEXT("CabinetMesh"), Root, nullptr);
	CabinetMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CabinetMesh->SetCollisionProfileName(TEXT("BlockAll"));

	GlassMesh = ShopKioskPrivate::MakeMesh(this, TEXT("GlassMesh"), Root, nullptr);
	GlassMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GlassMesh->SetCollisionProfileName(TEXT("BlockAll"));
	GlassMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // aim through the glass

	ScreenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScreenText"));
	ScreenText->SetupAttachment(Root);
	ScreenText->SetRelativeLocation(FVector(30.f, 0.f, 215.f));
	ScreenText->SetHorizontalAlignment(EHTA_Center);
	ScreenText->SetWorldSize(7.f);
	ScreenText->SetTextRenderColor(FColor(120, 220, 255));

	DisplayOrigin = ShopKioskPrivate::MakeScene(this, TEXT("DisplayOrigin"), Root, FVector(12.f, -48.f, 175.f));

	ArmBase = ShopKioskPrivate::MakeScene(this, TEXT("ArmBase"), Root, FVector(-28.f, 0.f, 95.f));
	TurretPivot = ShopKioskPrivate::MakeScene(this, TEXT("TurretPivot"), ArmBase, FVector::ZeroVector);
	TurretMesh = ShopKioskPrivate::MakeMesh(this, TEXT("TurretMesh"), TurretPivot, CylinderMesh.Object);
	ShoulderPivot = ShopKioskPrivate::MakeScene(this, TEXT("ShoulderPivot"), TurretPivot, FVector(0.f, 0.f, ShoulderHeight));
	UpperArmMesh = ShopKioskPrivate::MakeMesh(this, TEXT("UpperArmMesh"), ShoulderPivot, CylinderMesh.Object);
	ElbowPivot = ShopKioskPrivate::MakeScene(this, TEXT("ElbowPivot"), ShoulderPivot, FVector(UpperArmLength, 0.f, 0.f));
	ForearmMesh = ShopKioskPrivate::MakeMesh(this, TEXT("ForearmMesh"), ElbowPivot, CylinderMesh.Object);
	GripperPivot = ShopKioskPrivate::MakeScene(this, TEXT("GripperPivot"), ElbowPivot, FVector(ForearmLength, 0.f, 0.f));
	GripperMesh = ShopKioskPrivate::MakeMesh(this, TEXT("GripperMesh"), GripperPivot, CubeMesh.Object);
	CarriedMesh = ShopKioskPrivate::MakeMesh(this, TEXT("CarriedMesh"), GripperPivot, nullptr);
	CarriedMesh->SetRelativeLocation(FVector(ShopKioskPrivate::GripOffset, 0.f, 0.f));
	CarriedMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // the gripper points down: keep the item upright
	CarriedMesh->SetVisibility(false);

	ArmRest = ShopKioskPrivate::MakeScene(this, TEXT("ArmRest"), Root, FVector(-12.f, 0.f, 135.f));

	Hatch = CreateDefaultSubobject<UShopHatchComponent>(TEXT("Hatch"));
	Hatch->SetupAttachment(Root);
	Hatch->SetRelativeLocation(FVector(25.f, 0.f, 70.f));

	HatchItemMesh = ShopKioskPrivate::MakeMesh(this, TEXT("HatchItemMesh"), Hatch, nullptr);
	HatchItemMesh->SetVisibility(false);

	ServoAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ServoAudio"));
	ServoAudio->SetupAttachment(GripperPivot);
	ServoAudio->bAutoActivate = false;

	if (SphereMesh.Succeeded())
	{
		// Joint knuckle on the elbow (purely visual).
		UStaticMeshComponent* Knuckle = ShopKioskPrivate::MakeMesh(this, TEXT("ElbowKnuckle"), ElbowPivot, SphereMesh.Object);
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
			const FGameplayTag Ended = ShopKioskPrivate::RuntimeTag(TEXT("Event.Incident.Resolved"));
			// Escalated: a short circuit may start cutting the power. Active: incidents already running.
			for (const TCHAR* EventName : { TEXT("Event.Incident.Triggered"), TEXT("Event.Incident.Escalated"), TEXT("Event.Incident.Active") })
			{
				const FGameplayTag Changed = ShopKioskPrivate::RuntimeTag(EventName);
				if (Changed.IsValid())
				{
					BusHandles.Emplace(Changed, Bus->SubscribeNative(Changed, this, [WeakThis](const FEventContext& Context)
					{
						if (AShopKiosk* Self = WeakThis.Get()) { Self->HandleIncident(Context, true); }
					}));
				}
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
	const FGameplayTag IncidentQuery = ShopKioskPrivate::RuntimeTag(TEXT("Event.Incident.Query"));
	UGameplayEventBus* IncidentBus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (IncidentBus && IncidentQuery.IsValid())
	{
		IncidentBus->Broadcast(IncidentQuery, FEventContext::Make(IncidentQuery, this));
	}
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
		: DisplayOrigin->GetComponentLocation()) + FVector(0.f, 0.f, ShopKioskPrivate::GripOffset));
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

#undef LOCTEXT_NAMESPACE
