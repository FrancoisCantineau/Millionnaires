#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ShortcutComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutOpened, bool, bFromSave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShortcutLockedSide, AActor*, Interactor);

/**
 * Makes an actor a shortcut that is opened once and stays open (saved).
 * Typical use, in the door / hatch / gate Blueprint:
 *   Interact -> TryUnlock(Interactor) ; OnOpened -> play the opening (or snap open if bFromSave)
 *   OnLockedSide -> "locked from the other side" sound / message.
 *
 * One-way: only an interactor standing on the unlock side can open it. The unlock side is the
 * actor's forward (red arrow) side by default; flip bUnlockFromForwardSide to use the back side.
 */
UCLASS(ClassGroup = (Shortcuts), meta = (BlueprintSpawnableComponent))
class SHIPSHORTCUTS_API UShortcutComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShortcutComponent();

	/** Unique id, ex: Shortcut.Atrium.LadderHatch. Two actors with the same tag open together. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	FGameplayTag ShortcutTag;

	/** Only openable from one side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut")
	bool bOneWay = true;

	/** Unlock side = in front of the actor (its forward vector). False = behind it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shortcut", meta = (EditCondition = "bOneWay"))
	bool bUnlockFromForwardSide = true;

	/** Opens the shortcut if Interactor is on the right side. Returns true if open (now or already). */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	bool TryUnlock(AActor* Interactor);

	/** Opens it whatever the side (scripted unlock, power restored, debug). */
	UFUNCTION(BlueprintCallable, Category = "Shortcut")
	void ForceUnlock();

	UFUNCTION(BlueprintPure, Category = "Shortcut")
	bool IsUnlocked() const;

	/** True if Interactor stands on the side it can be opened from. */
	UFUNCTION(BlueprintPure, Category = "Shortcut")
	bool IsOnUnlockSide(const AActor* Interactor) const;

	/** The shortcut opens. bFromSave = it was already open (level load / save loaded): no animation, no sound. */
	UPROPERTY(BlueprintAssignable, Category = "Shortcut")
	FOnShortcutOpened OnOpened;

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

	void ApplyOpenedState(bool bFromSave);

	class UShortcutSubsystem* GetShortcuts() const;

	bool bOpened = false;
};
