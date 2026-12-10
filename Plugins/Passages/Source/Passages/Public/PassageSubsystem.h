#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "PassageSubsystem.generated.h"

class APassageBase;
struct FEventContext;

/** What is saved: the passages opened for good (grilles kicked out, hatches unscrewed). */
USTRUCT()
struct PASSAGES_API FPassagesSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> OpenedPassages;
};

/** A seal order: the bulkheads of Zone (and its sub-zones) on Floor close for Reason. */
USTRUCT(BlueprintType)
struct PASSAGES_API FPassageSeal
{
	GENERATED_BODY()

	/** Empty = everywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passage", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** -1 = every floor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passage")
	int32 Floor = -1;

	/** Why (an incident tag, Passage.Seal.Manual...). Bulkheads may only accept some reasons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passage")
	FGameplayTag Reason;

	bool operator==(const FPassageSeal& Other) const
	{
		return Zone == Other.Zone && Floor == Other.Floor && Reason == Other.Reason;
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPassageSubsystemChanged, APassageBase*, Passage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPassagesEvent);

/**
 * The memory and the switchboard of passages, for the whole game.
 * - Remembers the passages opened for good (saved through SaveFramework, global record "Passages").
 * - Knows the live passages of the loaded levels (they register themselves) so bridges can drive
 *   them: power (SetPowered on each), sealing orders (SealZone / UnsealZone, read by bulkheads).
 * - Event bus: opens passages on Event.Passage.OpenRequested (link tags in AdditionalTags, or Name
 *   = a passage id, remembered even if that passage is not loaded).
 * Seal orders are not saved: whoever gives them (a bridge from the incidents, a script) gives them
 * again after a load.
 * Console: passage.list, passage.seal <Zone> [Floor], passage.unseal [Zone], passage.open <Id|Tag>.
 */
UCLASS()
class PASSAGES_API UPassageSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UPassageSubsystem* Get(const UObject* WorldContextObject);

	// --- Live passages ----------------------------------------------------------------------

	void RegisterPassage(APassageBase* Passage);
	void UnregisterPassage(APassageBase* Passage);
	void NotifyPassageChanged(APassageBase* Passage);

	/** Every passage of the loaded levels. */
	UFUNCTION(BlueprintCallable, Category = "Passages")
	TArray<APassageBase*> GetPassages() const;

	/** The loaded passage with this id (PassageId or actor path), or null. */
	UFUNCTION(BlueprintPure, Category = "Passages")
	APassageBase* FindPassage(FName PassageId) const;

	/** Opens the passages with this link tag (exact) or this id. Returns how many were loaded. */
	UFUNCTION(BlueprintCallable, Category = "Passages")
	int32 OpenPassages(FGameplayTag LinkTag, FName PassageId, bool bInstant = false);

	/** A passage changed (power, open, sealed, stuck). */
	UPROPERTY(BlueprintAssignable, Category = "Passages")
	FOnPassageSubsystemChanged OnPassageChanged;

	/** A passage appeared (level streamed in) or disappeared: lists must be rebuilt. */
	UPROPERTY(BlueprintAssignable, Category = "Passages")
	FOnPassagesEvent OnPassagesListChanged;

	// --- Opened for good --------------------------------------------------------------------

	void MarkOpened(FName PassageId);
	void MarkClosed(FName PassageId);

	UFUNCTION(BlueprintPure, Category = "Passages")
	bool IsMarkedOpened(FName PassageId) const { return OpenedPassages.Contains(PassageId); }

	/** A save was loaded: placed passages reload their state. */
	UPROPERTY(BlueprintAssignable, Category = "Passages")
	FOnPassagesEvent OnPassagesRestored;

	/** New game: forgets every opened passage. */
	UFUNCTION(BlueprintCallable, Category = "Passages")
	void ResetPassages();

	// --- Sealing ----------------------------------------------------------------------------

	/** Orders the bulkheads of Zone (empty = everywhere) on Floor (-1 = all) to close for Reason
	 *  (empty = Passage.Seal.Manual). The same order twice counts once. */
	UFUNCTION(BlueprintCallable, Category = "Passages|Seal")
	void SealZone(FGameplayTag InZone, int32 InFloor = -1, FGameplayTag Reason = FGameplayTag());

	/** Removes the orders matching exactly Zone / Floor / Reason. An empty Reason removes every
	 *  reason of that Zone / Floor. */
	UFUNCTION(BlueprintCallable, Category = "Passages|Seal")
	void UnsealZone(FGameplayTag InZone, int32 InFloor = -1, FGameplayTag Reason = FGameplayTag());

	/** Replaces every order given for Reason with Seals (bridges recompute theirs this way). */
	UFUNCTION(BlueprintCallable, Category = "Passages|Seal")
	void SetSealsForReason(FGameplayTag Reason, const TArray<FPassageSeal>& Seals);

	/** Removes every order whose reason matches Reason (with children). Empty = all orders. */
	UFUNCTION(BlueprintCallable, Category = "Passages|Seal")
	void ClearSeals(FGameplayTag Reason);

	UFUNCTION(BlueprintPure, Category = "Passages|Seal")
	TArray<FPassageSeal> GetSeals() const { return Seals; }

	/**
	 * True if an order reaches a bulkhead placed in Zone on Floor and its reason is accepted
	 * (AcceptedReasons empty = any; otherwise the reason must match one of them, children included).
	 * OutReason = the first matching order's reason.
	 */
	UFUNCTION(BlueprintPure, Category = "Passages|Seal")
	bool IsSealed(FGameplayTag InZone, int32 InFloor, const FGameplayTagContainer& AcceptedReasons, FGameplayTag& OutReason) const;

	/** Seal orders changed: bulkheads re-check. */
	UPROPERTY(BlueprintAssignable, Category = "Passages|Seal")
	FOnPassagesEvent OnSealsChanged;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	TArray<TWeakObjectPtr<APassageBase>> Passages;
	TSet<FName> OpenedPassages;
	TArray<FPassageSeal> Seals;
	FDelegateHandle OpenRequestHandle;

	void HandleOpenRequested(const FEventContext& Context);
};
