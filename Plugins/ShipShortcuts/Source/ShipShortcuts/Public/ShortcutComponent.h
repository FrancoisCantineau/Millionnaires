#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "ShortcutTypes.h"
#include "ShortcutComponent.generated.h"

class UShortcutSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutOpened, bool, bFromSave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShortcutClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShortcutStep, int32, StepsDone, bool, bFromSave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutLockedSide, AActor*, Interactor);

/**
 * Makes an actor a shortcut that is opened once and stays open (saved). AShortcutDoor, AShortcutLadder and
 * AShortcutDebris are ready-made; on any other actor:
 *   Interact -> TryUnlock(Interactor) ; OnOpened -> play the opening (or snap open if bFromSave)
 *   OnClosed -> snap shut (an older save was loaded) ; OnLockedSide -> "barred on the other side".
 *
 * - Opens From: only someone on that side can open it.
 * - Steps: work done in several times (debris cleared piece by piece), kept in the save.
 * - Linked Actors: ordinary doors (ILockableInterface: AShipDoor...) unlocked with it; bridges handle others
 *   (a traversal ladder is climbable once the shortcut is open).
 * - The player spots it by coming close with it in view, or by trying it: from then on maps show it.
 */
UCLASS(ClassGroup = (Shortcuts), meta = (BlueprintSpawnableComponent))
class SHIPSHORTCUTS_API UShortcutComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShortcutComponent();

	/** Unique id, ex: Shortcut.Base.ServiceDoor. Two actors with the same tag open together (both ends of
	 *  a duct). Empty = local, not saved, on no map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (Categories = "Shortcut"))
	FGameplayTag ShortcutTag;

	/** Someone must stand on this side of the actor to open it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	EShortcutSide OpensFrom = EShortcutSide::Front;

	/** How many times the work must be done before it opens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (ClampMin = "1"))
	int32 Steps = 1;

	/** Locked until it opens, unlocked with it (ILockableInterface: a ship door...). Bridges read it too. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Shortcut")
	TArray<TObjectPtr<AActor>> LinkedActors;

	/** The player spots it from this far, with it in view (cm). 0 = only by trying it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (ClampMin = "0.0", Units = "cm"))
	float SpotDistance = 500.f;

	/** Opens the shortcut if Interactor is on the right side. Returns true if open (now or already). */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	bool TryUnlock(AActor* Interactor);

	/** One step of the work is done; the last one opens it. */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	void CompleteStep(AActor* Worker);

	/** Opens it whatever the side (scripted unlock, debug). */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	void ForceUnlock(AActor* Opener = nullptr);

	/** Tried from the wrong side: spotted, and OnLockedSide. */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	void ReportWrongSide(AActor* Interactor);

	UFUNCTION(BlueprintPure, Category = "Shortcut")
	bool IsUnlocked() const;

	UFUNCTION(BlueprintPure, Category = "Shortcut")
	int32 GetStepsDone() const { return StepsDone; }

	/** True if Interactor stands on the side it can be opened from. */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	bool IsOnUnlockSide(const AActor* Interactor) const;

	/** What the wrong side tells ("Barred on the other side"). */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	FText GetWrongSideText() const;

	/** The shortcut opens. bFromSave = it was already open (level load / save loaded): no animation, no sound. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutOpened OnOpened;

	/** Shut again, at once: the save loaded is older than its opening. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutClosed OnClosed;

	/** The steps done changed (not fired for the last one, which opens it). */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutStep OnStep;

	/** Someone tried to open it from the wrong side. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutLockedSide OnLockedSide;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleShortcutUnlocked(FGameplayTag UnlockedTag);

	UFUNCTION()
	void HandleShortcutsRestored();

	/** Is the player close, with it in view? */
	void CheckSpotted();

	void ApplyOpenedState(bool bFromSave);
	void ApplyClosedState();
	void LockLinkedActors(bool bLocked) const;

	UShortcutSubsystem* GetShortcuts() const;

	bool bOpened = false;
	int32 StepsDone = 0;
	FTimerHandle SpotTimer;
};
