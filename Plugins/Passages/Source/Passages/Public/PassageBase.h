#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "PassageBase.generated.h"

class APassageBase;
class UPassageHandleComponent;
class UPassageSubsystem;
class USoundBase;

/** What a passage is, for maps and bridges. */
UENUM(BlueprintType)
enum class EPassageKind : uint8
{
	Elevator,
	Bulkhead,
	Chute,
	Hatch,
	Other
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPassageChanged, APassageBase*, Passage);

/**
 * Base of every passage actor (elevator, bulkhead, chute, hatch).
 *
 * - Identity: PassageId names it in saves and on maps (a deck map link id); LinkTag ties it to a
 *   shortcut (ShipShortcuts bridge). Zone / Floor place it for power cuts and sealing.
 * - Power: a passage with bNeedsPower stops working when a bridge (or Blueprint) calls
 *   SetPowered(false). Passages never look for the power system themselves.
 * - Interaction: the player uses UPassageHandleComponent boxes placed on the actor (buttons,
 *   cranks, the two sides of a grille); each one calls HandleUsed with its HandleId and Index.
 * - Every state change fires OnPassageChanged (maps redraw, bridges react).
 */
UCLASS(Abstract, Blueprintable)
class PASSAGES_API APassageBase : public AActor
{
	GENERATED_BODY()

public:
	APassageBase();

	// --- Identity --------------------------------------------------------------------------

	/** Id in saves and on maps (the deck map link id, e.g. "q_chute_laundry"). Empty = the actor's
	 *  path in its level (saved, but not on any map). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FName PassageId;

	/** Shortcut this passage belongs to (e.g. Shortcut.Quarters.LaundryChute). Published with its
	 *  events; the shortcuts bridge unlocks it when the passage opens, and opens the passage when the
	 *  shortcut is unlocked elsewhere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FGameplayTag LinkTag;

	/** Area it belongs to (hierarchical: sealing or cutting Zone.Quarter reaches Zone.Quarter.Deck2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Floor / deck index, for cuts limited to one floor. -1 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	int32 Floor = -1;

	/** Name in prompts ("Service elevator", "Laundry chute"). Empty = the kind's default name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FText PassageName;

	/** Stops working without power (elevators, motorised bulkheads). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage|Power")
	bool bNeedsPower = false;

	// --- State -----------------------------------------------------------------------------

	/** Power supply, set by a bridge or a script. Ignored when bNeedsPower is off. */
	UFUNCTION(BlueprintCallable, Category = "Passage")
	void SetPowered(bool bNewPowered);

	/** Source (a bridge, a script) says it is broken down, or no longer. Out of service, it behaves as
	 *  without power, whatever Needs Power says, until every source gives it back. */
	UFUNCTION(BlueprintCallable, Category = "Passage")
	void SetOutOfService(FName Source, bool bOutOfService);

	UFUNCTION(BlueprintPure, Category = "Passage")
	bool IsOutOfService() const { return OutOfServiceSources.Num() > 0; }

	/** True when it works (powered or does not need power, and not out of service). */
	UFUNCTION(BlueprintPure, Category = "Passage")
	bool IsPowered() const { return (!bNeedsPower || bPowered) && !IsOutOfService(); }

	UFUNCTION(BlueprintPure, Category = "Passage")
	virtual EPassageKind GetPassageKind() const { return EPassageKind::Other; }

	/** Can someone go through right now (open hatch, unsealed bulkhead, working elevator)? */
	UFUNCTION(BlueprintPure, Category = "Passage")
	virtual bool IsPassable() const { return true; }

	/** Opens it for good if it is something that opens (hatch). bInstant: no animation, no sound
	 *  (state restored from a save, shortcut unlocked elsewhere). */
	UFUNCTION(BlueprintCallable, Category = "Passage")
	virtual void ForceOpen(bool bInstant) {}

	/** Id used in saves and events: PassageId, else the actor's path. */
	UFUNCTION(BlueprintPure, Category = "Passage")
	FName GetPersistentId() const;

	/** PassageName, else the kind's default name. */
	UFUNCTION(BlueprintPure, Category = "Passage")
	FText GetPassageName() const;

	/** Any change of state (power, open, sealed, stuck). */
	UPROPERTY(BlueprintAssignable, Category = "Passage")
	FOnPassageChanged OnPassageChanged;

	// --- Handles (called by UPassageHandleComponent) ------------------------------------------

	virtual void HandleUsed(UPassageHandleComponent* Handle, AActor* User) {}

	/** Prompt of a handle. Empty = nothing to do there now (the interaction trace looks further). */
	virtual FText GetHandlePrompt(const UPassageHandleComponent* Handle) const { return FText::GetEmpty(); }

	// --- Helpers for subclasses and bridges ----------------------------------------------------

	/** Noise heard by the AI (AIPerception hearing). Range 0 = the listener's hearing range. */
	void ReportNoise(const FVector& Location, float Loudness, float Range, AActor* NoiseInstigator, FName Tag) const;

	void PlaySoundAt(USoundBase* Sound, const FVector& Location) const;

	/** Publishes EventTag on the event bus with this passage's id, zone and link tag. */
	void Publish(const FGameplayTag& EventTag, AActor* EventInstigator, float Magnitude = 0.f) const;

	/** Fires OnPassageChanged and tells the subsystem. */
	void NotifyChanged();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** It works again, or no longer (power, out of service). */
	virtual void OnPowerChanged(bool bHasPower) {}

	UFUNCTION(BlueprintImplementableEvent, Category = "Passage", meta = (DisplayName = "On Power Changed"))
	void BP_OnPowerChanged(bool bHasPower);

	/** Default name of this kind of passage in prompts. */
	virtual FText GetDefaultPassageName() const;

	UPassageSubsystem* GetPassageSubsystem() const;

	/** The local player's pawn (prompts are computed for them). */
	const AActor* GetLocalViewer() const;

private:
	/** Tells the subclass and the listeners if IsPowered() is no longer what it was. */
	void NotifyIfPowerChanged(bool bWasPowered);

	bool bPowered = true;
	TSet<FName> OutOfServiceSources;
};
