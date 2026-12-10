#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "AccessLockComponent.generated.h"

class UItemDefinition;
class USoundBase;
class UAccessSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAccessLockChanged, bool, bLocked, AActor*, ByWho);

/**
 * The lock of an actor implementing ILockableInterface (AShipDoor, ALootContainer, a hatch...).
 * Add it to the actor: it locks it at start, and while it is locked the player interacts with
 * THIS component (InteractionSystem rule), which tries, in order:
 *  1. a key: an item in the player's inventories with a Key fragment opening RequiredKey;
 *  2. a code: the player learned CodeKnowledge (read a note, heard a voice log);
 *  3. force: the player carries an item of ForceToolCategory (crowbar). Takes ForceSeconds and is
 *     LOUD (heard by creatures, adds tension through Event.Access.Forcing). A design dilemma:
 *     look for the key, or make noise now;
 *  4. otherwise the access is denied and the prompt says what is missing (LockedHint).
 * It also opens on its own when one of UnlockOnEvents arrives on the event bus (power restored,
 * a quest step...). Once open it stays open (saved), unless bRelockable.
 */
UCLASS(ClassGroup = (Access), meta = (BlueprintSpawnableComponent))
class ACCESSCONTROL_API UAccessLockComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UAccessLockComponent();

	/** Key id asked (Key.Quarters.Cabin12). Empty = no key opens it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	FGameplayTag RequiredKey;

	/** The key is taken when used (single-use keycard). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	bool bConsumeKey = false;

	/** Knowledge that opens it (Knowledge.Code.Infirmary). Empty = no code. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	FGameplayTag CodeKnowledge;

	/** Shown when typing it ("4721"). Purely cosmetic. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	FText CodeDisplay;

	/** Items with this category force the lock. Empty = cannot be forced. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Force")
	FGameplayTag ForceToolCategory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Force", meta = (ClampMin = "0.0"))
	float ForceSeconds = 3.f;

	/** Noise reported to the AI every second while forcing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Force", meta = (ClampMin = "0.0"))
	float ForceNoiseLoudness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Force", meta = (ClampMin = "0.0"))
	float ForceNoiseRange = 2500.f;

	/** Bus events that open the lock (Sender must be the owner unless bAnySender). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Remote")
	FGameplayTagContainer UnlockOnEvents;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Remote")
	bool bAnySender = true;

	/** Starts locked (off = only locked later by script). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	bool bStartLocked = true;

	/** Can be locked again by Lock() and is not remembered as open. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	bool bRelockable = false;

	/** Name in prompts ("Porte de l'infirmerie", "Coffre"). Empty = "Verrou". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Text")
	FText LockName;

	/** What the player is told when nothing works ("Badge de sécurité requis"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Text")
	FText LockedHint;

	/** Save id. Empty = owner's path in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access")
	FName PersistentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Sound")
	TObjectPtr<USoundBase> UnlockSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Sound")
	TObjectPtr<USoundBase> DeniedSound;

	/** Played once when forcing starts (prying, metal bending). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Access|Sound")
	TObjectPtr<USoundBase> ForceSound;

	// --- API ---------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Access")
	void Unlock(AActor* ByWho, FGameplayTag Method);

	UFUNCTION(BlueprintCallable, Category = "Access")
	void Lock();

	UFUNCTION(BlueprintPure, Category = "Access")
	bool IsLocked() const { return bLocked; }

	UFUNCTION(BlueprintPure, Category = "Access")
	bool IsBeingForced() const { return bForcing; }

	/** The key item Actor would use, or null. */
	UFUNCTION(BlueprintPure, Category = "Access")
	UItemDefinition* FindKeyFor(const AActor* Actor) const;

	UFUNCTION(BlueprintPure, Category = "Access")
	UItemDefinition* FindForceToolFor(const AActor* Actor) const;

	UFUNCTION(BlueprintPure, Category = "Access")
	bool KnowsCode() const;

	UFUNCTION(BlueprintPure, Category = "Access")
	FName GetPersistentId() const;

	/** Locked / unlocked (status light, sound, animation in Blueprint). */
	UPROPERTY(BlueprintAssignable, Category = "Access")
	FOnAccessLockChanged OnLockChanged;

	UPROPERTY(BlueprintAssignable, Category = "Access")
	FOnAccessLockChanged OnAccessDenied;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bLocked = true;
	bool bForcing = false;
	float ForceElapsed = 0.f;
	TWeakObjectPtr<AActor> Forcer;
	FTimerHandle ForceTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	UAccessSubsystem* GetAccessSubsystem() const;
	void ApplyToOwner(AActor* ByWho);
	void ForceTick();
	void Publish(const FGameplayTag& EventTag, AActor* ByWho, const FGameplayTag& Extra = FGameplayTag());
	FText GetDisplayLockName() const;
	const AActor* GetLocalViewer() const;

	UFUNCTION()
	void HandleAccessRestored();
};
