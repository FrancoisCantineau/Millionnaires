#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "LockableInterface.h"
#include "InventoryTypes.h"
#include "LootTable.h"
#include "LootContainer.generated.h"

class UInventoryComponent;
class ULootSubsystem;
class USoundBase;
class UStaticMeshComponent;

/** How the door / lid / drawer of a container moves when it opens. */
UENUM(BlueprintType)
enum class ELootContainerMotion : uint8
{
	/** Nothing moves (a body, an open shelf, a bag). */
	None,
	/** Turns around the DoorPivot (locker door, fridge, lid): OpenRotation. */
	Hinge,
	/** Slides (drawer, sliding panel): OpenOffset. */
	Slide
};

UENUM(BlueprintType)
enum class ELootContainerState : uint8
{
	Closed,
	/** Opening and being searched (SearchDuration). */
	Searching,
	Open
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLootContainerEvent, ALootContainer*, Container, AActor*, Interactor);

/**
 * A container the player searches: crew locker, fridge, toolbox, medical cabinet, desk drawer,
 * passenger luggage, a body...
 *
 * - Filled ONCE, the first time it is opened: from the zone provider (ILootZoneProvider, the
 *   ship's zone stocks shared with Dispatch) when bUseZoneDistribution is on and a provider
 *   answers, otherwise from LootTable. FixedItems and injected items (a key...) are always added.
 *   EmptyChance makes some containers already emptied by someone else.
 * - First interaction: opens it (door motion) and searches it for SearchDuration. Searching
 *   makes noise the creatures can hear (AI hearing) and publishes Event.Loot.Opened.
 * - Next interaction: takes everything that fits into the player's inventories.
 * - Lockable: while locked, a lock component on the actor (AccessControl: key, keypad, crowbar)
 *   receives the interaction. Without one, the container just rattles.
 * - Its state (filled, opened, what is left) is remembered by ULootSubsystem and saved.
 *
 * Build: a Blueprint child per container family with its meshes, sounds and ContainerTags;
 * place DoorPivot on the hinge, DoorMesh under it.
 */
UCLASS(Blueprintable)
class LOOTSYSTEM_API ALootContainer : public AActor, public IInteractionInterface, public ILockableInterface
{
	GENERATED_BODY()

public:
	ALootContainer();

	// --- Components ------------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Hinge or slide origin. The door moves with it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<USceneComponent> DoorPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	/** What is inside once filled. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<UInventoryComponent> Inventory;

	// --- What it holds -----------------------------------------------------------------------

	/** Name in prompts ("Locker", "Fridge"...). Empty = game text Loot.DefaultContainerName ("Locker"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FText ContainerName;

	/** ContainerName, or the default name when it is empty. */
	UFUNCTION(BlueprintPure, Category = "Loot")
	FText GetContainerDisplayName() const;

	/** Kind of container (Container.Locker...). Drives what the zone provider puts inside. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FGameplayTagContainer ContainerTags;

	/** Zone (Zone.*). Empty = asked to the zone provider from the location (zone volumes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FGameplayTag Zone;

	/** Ask the zone provider first (shared stocks). Falls back to LootTable if none answers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	bool bUseZoneDistribution = true;

	/** Number of picks among the zone candidates. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0"))
	FIntPoint ZoneRolls = FIntPoint(1, 3);

	/** Own loot table (used when no zone provider answers, or when bUseZoneDistribution is off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<ULootTable> LootTable;

	/** Always inside (a note, a specific key, a story item). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FLootDrop> FixedItems;

	/** Chance (0..1) that the random part is empty: someone came first. Fixed and injected items stay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EmptyChance = 0.15f;

	/** Stable id for the save. Empty = built from the actor's path in its level (fine for placed
	 *  containers). Set it by hand for spawned containers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Save")
	FName PersistentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Save")
	bool bRememberState = true;

	// --- Searching ---------------------------------------------------------------------------

	/** Seconds between opening and being able to take (rummaging). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Search", meta = (ClampMin = "0.0"))
	float SearchDuration = 1.2f;

	/** Noise reported to the AI hearing when opened (0 = silent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Search", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.6f;

	/** Max distance the noise can be heard at (0 = the listeners' own hearing range). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Search", meta = (ClampMin = "0.0"))
	float NoiseRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Search")
	FName NoiseTag = TEXT("Loot");

	/** Opening again an emptied container closes it (lets the player tidy up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Search")
	bool bCanCloseWhenEmpty = true;

	// --- Motion ------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Motion")
	ELootContainerMotion Motion = ELootContainerMotion::Hinge;

	/** DoorPivot rotation when open (relative to closed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Motion")
	FRotator OpenRotation = FRotator(0.f, 105.f, 0.f);

	/** DoorPivot displacement when open (relative to closed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Motion")
	FVector OpenOffset = FVector(40.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Motion", meta = (ClampMin = "0.05"))
	float OpenDuration = 0.6f;

	// --- Lock --------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Lock")
	bool bStartLocked = false;

	// --- Sounds ------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Sound")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Sound")
	TObjectPtr<USoundBase> CloseSound;

	/** Rummaging, played during the search. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Sound")
	TObjectPtr<USoundBase> SearchSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Sound")
	TObjectPtr<USoundBase> LockedSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot|Sound")
	TObjectPtr<USoundBase> TakeSound;

	// --- API ---------------------------------------------------------------------------------

	/** Opens and searches (fills it the first time). No-op if locked or already open. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void OpenContainer(AActor* Interactor);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void CloseContainer();

	/** Moves everything that fits into Taker's inventories. Returns the units moved. */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	int32 TakeAll(AActor* Taker);

	/** Rolls the contents now if not done yet (e.g. to show them on a scanner). */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void FillIfNeeded();

	/** Adds an item right away (fills first so the roll does not happen after). */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	void AddItemToContents(UItemDefinition* Item, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "Loot")
	ELootContainerState GetContainerState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Loot")
	bool IsFilled() const { return bFilled; }

	UFUNCTION(BlueprintPure, Category = "Loot")
	bool IsEmpty() const;

	UFUNCTION(BlueprintPure, Category = "Loot")
	TArray<FLootDrop> GetContents() const;

	UFUNCTION(BlueprintPure, Category = "Loot")
	FName GetPersistentId() const;

	UPROPERTY(BlueprintAssignable, Category = "Loot")
	FOnLootContainerEvent OnOpened;

	UPROPERTY(BlueprintAssignable, Category = "Loot")
	FOnLootContainerEvent OnSearched;

	UPROPERTY(BlueprintAssignable, Category = "Loot")
	FOnLootContainerEvent OnItemsTaken;

	/** Blueprint hooks for effects (dust, flies on a body, a note sliding out...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Loot")
	void ReceiveSearched(AActor* Interactor, bool bFoundSomething);

	UFUNCTION(BlueprintImplementableEvent, Category = "Loot")
	void ReceiveLockedAttempt(AActor* Interactor);

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	//~ ILockableInterface
	virtual void ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator) override;
	virtual bool IsLockEngaged_Implementation() const override { return bLocked; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	ELootContainerState State = ELootContainerState::Closed;
	bool bFilled = false;
	bool bOpenedOnce = false;
	bool bLocked = false;
	bool bRestoring = false;

	/** 0 = closed, 1 = open. */
	float DoorAlpha = 0.f;
	float DoorTarget = 0.f;
	FTransform DoorClosedTransform;

	FTimerHandle SearchTimer;
	TWeakObjectPtr<AActor> Searcher;
	FDelegateHandle InjectionHandle;
	FDelegateHandle BusInjectHandle;

	ULootSubsystem* GetLootSubsystem() const;
	void RollContents();
	void ReceiveInjections();
	void FinishSearch();
	void SetDoorTarget(float Target, bool bInstant);
	void ApplyDoorAlpha();
	void SaveState();
	void LoadState();
	void Publish(const FGameplayTag& EventTag, AActor* EventInstigator, UObject* Payload = nullptr);

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleLootStateRestored();
};
