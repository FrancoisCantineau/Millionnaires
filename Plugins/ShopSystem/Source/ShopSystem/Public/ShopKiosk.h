#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "ShopCatalog.h"
#include "ShopKiosk.generated.h"

class UAudioComponent;
class UItemDefinition;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;
class UShopHatchComponent;
class UShopSlotComponent;
class UShopSubsystem;
struct FEventContext;

UENUM(BlueprintType)
enum class EShopKioskState : uint8
{
	Idle,
	/** The arm goes to the item. */
	ToSlot,
	Grabbing,
	/** The arm carries the item to the hatch. */
	ToHatch,
	Releasing,
	/** The arm goes back to rest. */
	ToRest
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKioskPurchase, AShopKiosk*, Kiosk, UItemDefinition*, Item, AActor*, Buyer);

/**
 * An automated shop of the liner, still running among the dead: a glass display case with the
 * items on shelves and a jointed robotic arm behind them.
 *
 * Buying: look at an item through the glass (each item has an invisible slot box): the prompt
 * shows the price and the stock; use it once to select, again within ConfirmSeconds to pay.
 * The arm turns, reaches the item, lifts it to the delivery hatch and drops it; take it from the
 * hatch. Paid with the money items in the buyer's inventories (UWalletLibrary).
 * Selling: with a catalog that buys items, use the kiosk body to sell the valuables you carry.
 *
 * The arm is procedural (turret yaw + two-bone IK in its vertical plane): no animation asset.
 * Default meshes are engine shapes; replace them in a Blueprint child (keep bAutoLayoutArm to
 * have them stretched to the arm lengths, or lay them out yourself).
 * Without power (incident Incident.AffectsSystem.Power on PowerZone, or SetPowered(false)) it
 * goes dark and the arm freezes where it is, item in hand.
 * Stock and the hatch content are saved (UShopSubsystem).
 */
UCLASS(Blueprintable)
class SHOPSYSTEM_API AShopKiosk : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AShopKiosk();

	// --- Components ------------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UStaticMeshComponent> CabinetMesh;

	/** Ignores the visibility channel so the player can aim at the items behind it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UStaticMeshComponent> GlassMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UTextRenderComponent> ScreenText;

	/** Top-left item of the display; the grid grows along +Y (columns) and -Z (rows). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<USceneComponent> DisplayOrigin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> ArmBase;

	/** Turns (yaw) to face the target. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> TurretPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<UStaticMeshComponent> TurretMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> ShoulderPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<UStaticMeshComponent> UpperArmMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> ElbowPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<UStaticMeshComponent> ForearmMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> GripperPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<UStaticMeshComponent> GripperMesh;

	/** Shows the item held by the gripper. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<UStaticMeshComponent> CarriedMesh;

	/** Where the gripper waits. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk|Arm")
	TObjectPtr<USceneComponent> ArmRest;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UShopHatchComponent> Hatch;

	/** Shows the item waiting in the hatch. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UStaticMeshComponent> HatchItemMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Kiosk")
	TObjectPtr<UAudioComponent> ServoAudio;

	// --- Settings ----------------------------------------------------------------------------

	/** Empty = game text Shop.DefaultKioskName ("Vending machine"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk")
	FText KioskName;

	/** KioskName, or the default name when it is empty. */
	UFUNCTION(BlueprintPure, Category = "Kiosk")
	FText GetKioskDisplayName() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk")
	TObjectPtr<UShopCatalog> Catalog;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Display", meta = (ClampMin = "1"))
	int32 Columns = 4;

	/** Distance between items: X = between columns (Y axis), Y = between rows (Z axis). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Display")
	FVector2D SlotSpacing = FVector2D(32.f, 38.f);

	/** Half size of each item's box (also the size an item is scaled to fit in). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Display")
	FVector SlotExtent = FVector(12.f, 13.f, 15.f);

	/** Select, then use again within this time to pay. 0 = buy at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk", meta = (ClampMin = "0.0"))
	float ConfirmSeconds = 3.f;

	/**
	 * Lines shown on the screen when idle, at random. Empty = the game texts Shop.IdleLine.*
	 * (Project Settings > Game Texts), else two neutral English lines.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Screen")
	TArray<FText> IdleLines;

	/** IdleLines, or the game's / default lines when it is empty. */
	UFUNCTION(BlueprintPure, Category = "Kiosk|Screen")
	TArray<FText> GetIdleLines() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "5.0"))
	float UpperArmLength = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "5.0"))
	float ForearmLength = 50.f;

	/** Height of the shoulder above ArmBase. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "0.0"))
	float ShoulderHeight = 20.f;

	/** Gripper speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "10.0"))
	float ArmSpeed = 70.f;

	/** How high the arm lifts between two points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "0.0"))
	float LiftHeight = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "0.0"))
	float GrabSeconds = 0.5f;

	/** Small random tremor of a worn-out arm (cm). 0 = precise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm", meta = (ClampMin = "0.0"))
	float Tremor = 0.6f;

	/** Stretches the default arm meshes to the arm lengths. Off when using your own meshes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Arm")
	bool bAutoLayoutArm = true;

	/** Power zone (Zone.*). Empty = never loses power by incident. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Power")
	FGameplayTag PowerZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Power")
	bool bStartPowered = true;

	/** Save id. Empty = path of the actor in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk")
	FName PersistentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Sound")
	TObjectPtr<USoundBase> ServoLoopSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Sound")
	TObjectPtr<USoundBase> AcceptSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Sound")
	TObjectPtr<USoundBase> DenySound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Sound")
	TObjectPtr<USoundBase> GrabSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kiosk|Sound")
	TObjectPtr<USoundBase> DropSound;

	// --- API ---------------------------------------------------------------------------------

	/** Starts a purchase (pays now). False if busy, out of stock, unpowered, hatch full or too poor. */
	UFUNCTION(BlueprintCallable, Category = "Kiosk")
	bool Purchase(int32 OfferIndex, AActor* Buyer);

	/** Gives the hatch content to Taker. Returns the units given. */
	UFUNCTION(BlueprintCallable, Category = "Kiosk")
	int32 TakeFromHatch(AActor* Taker);

	/** Sells every item of the catalog's sell categories Seller carries. Returns the money earned. */
	UFUNCTION(BlueprintCallable, Category = "Kiosk")
	int32 SellItems(AActor* Seller);

	UFUNCTION(BlueprintCallable, Category = "Kiosk")
	void SetPowered(bool bNewPowered);

	UFUNCTION(BlueprintPure, Category = "Kiosk")
	bool IsPowered() const { return bPowered; }

	UFUNCTION(BlueprintPure, Category = "Kiosk")
	bool IsBusy() const { return State != EShopKioskState::Idle; }

	UFUNCTION(BlueprintPure, Category = "Kiosk")
	EShopKioskState GetKioskState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Kiosk")
	int32 GetStockLeft(int32 OfferIndex) const;

	UFUNCTION(BlueprintPure, Category = "Kiosk")
	bool HasItemInHatch() const { return HatchItem != nullptr && HatchQuantity > 0; }

	UPROPERTY(BlueprintAssignable, Category = "Kiosk")
	FOnKioskPurchase OnPurchased;

	/** Called by the slot and hatch components. */
	void HandleSlotUsed(int32 OfferIndex, AActor* Interactor);
	FText GetSlotPrompt(int32 OfferIndex) const;
	FText GetHatchPrompt() const;

	//~ IInteractionInterface (the kiosk body: selling, status)
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	EShopKioskState State = EShopKioskState::Idle;
	bool bPowered = true;
	bool bScriptPowered = true;
	bool bCutByIncident = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UShopSlotComponent>> SlotBoxes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SlotMeshes;

	TArray<int32> StockLeft;

	UPROPERTY(Transient)
	TObjectPtr<UItemDefinition> HatchItem;
	int32 HatchQuantity = 0;

	// Purchase in progress.
	int32 ActiveOffer = INDEX_NONE;
	TWeakObjectPtr<AActor> ActiveBuyer;

	// Selection waiting for confirmation.
	int32 PendingOffer = INDEX_NONE;
	double PendingUntil = 0.0;

	// Arm leg, in ArmBase space.
	FVector LegStart = FVector::ZeroVector;
	FVector LegEnd = FVector::ZeroVector;
	FVector LegControl = FVector::ZeroVector;
	float LegDuration = 1.f;
	float LegElapsed = 0.f;
	float PauseLeft = 0.f;
	FVector GripperLocal = FVector::ZeroVector;

	FTimerHandle IdleLineTimer;
	/** Running incidents that cut our power (incident id = FEventContext::Name). */
	TSet<FName> CuttingIncidents;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	UShopSubsystem* GetShopSubsystem() const;
	FName GetPersistentId() const;
	const FShopOffer* GetOffer(int32 OfferIndex) const;
	void BuildDisplay();
	void RefreshSlotVisuals();
	void LayoutArmMeshes();
	void StartLeg(const FVector& ToLocal);
	FVector ToArmSpace(const FVector& World) const;
	void SolveArm(const FVector& TargetLocal);
	void AdvanceState();
	void SetScreen(const FText& Text, const FColor& Color);
	void ShowIdleLine();
	void SaveState();
	void LoadState();
	void ShowItemOn(UStaticMeshComponent* MeshComponent, const UItemDefinition* Item) const;
	void HandleIncident(const FEventContext& Context, bool bActive);
	void RefreshPower();
	int32 GetSellValue(const AActor* Seller) const;
	const AActor* GetLocalViewer() const;
	void Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload);

	UFUNCTION()
	void HandleShopsRestored();
};
