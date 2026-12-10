#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "SurvivorTypes.h"
#include "SurvivorComponent.generated.h"

class UAudioComponent;
class USurvivorDefinition;
struct FSurvivorSaveEntry;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSurvivorLineSpoken, const FText&, Subtitle, USoundBase*, Voice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSurvivorStateChanged, ESurvivorState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSurvivorDealDone, FName, DealId, bool, bPromiseKept);

/**
 * Makes any actor a barricaded survivor. Add it to the NPC Blueprint placed in its hideout, give it
 * a Definition (USurvivorDefinition: who it is, its deals) and its HideoutDoor (a lockable door),
 * and place an ASurvivorIntercom next to the door.
 *
 * Talking (intercom, or the survivor itself once the door is open): first a greeting, then the
 * current deal is offered; coming back with the condition met completes it. Each deal raises
 * Trust; once trusted enough (TrustToOpen) it opens its door. A dishonest survivor (Honesty < 1)
 * may break a promise: BrokenRewards are given instead (fake money, a wrong code). The less it
 * trusts the player, the more it lies.
 *
 * Bridges can make it Away (not home: nobody answers, the actor is hidden), Hostile, Detained.
 * Saved through USurvivorsSubsystem.
 */
UCLASS(ClassGroup = (Survivors), meta = (BlueprintSpawnableComponent))
class SURVIVORS_API USurvivorComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	USurvivorComponent();

	/** Stable id (save; a sabotage suspect with the same id is the same person). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	FName SurvivorId;

	/** Who it is: name, honesty, deals, lines. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<USurvivorDefinition> Definition;

	/** Opaque data for other systems (a crew profile if it can join the crew...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TObjectPtr<UObject> Profile;

	/** Door of its hideout (lockable). Locked at start while barricaded. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor")
	TSoftObjectPtr<AActor> HideoutDoor;

	/** Shows subtitles as debug text until a subtitle widget listens to OnLineSpoken. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survivor|Voice")
	bool bDebugSubtitles = true;

	// --- API ---------------------------------------------------------------------------------

	/** The player speaks to it. Via = the intercom used (voice played there), null = face to face. */
	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void Talk(AActor* Player, AActor* Via);

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void Speak(const FSurvivorLine& Line, AActor* Via = nullptr);

	UFUNCTION(BlueprintPure, Category = "Survivor")
	ESurvivorState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Survivor")
	float GetTrust() const { return Trust; }

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void AddTrust(float Delta);

	UFUNCTION(BlueprintPure, Category = "Survivor")
	bool HasMet() const { return bMet; }

	/** The deal it offers now (or will offer next time), false if none. */
	UFUNCTION(BlueprintPure, Category = "Survivor")
	bool GetCurrentDeal(FSurvivorDeal& OutDeal) const;

	UFUNCTION(BlueprintPure, Category = "Survivor")
	bool IsDealCompleted(FName DealId) const { return Completed.Contains(DealId); }

	/** The event awaited by this condition's deal already happened. */
	bool HasSeenEventFor(const USurvivorDealCondition* Condition) const;

	/** Chance to break the next promise (Honesty and Trust). */
	UFUNCTION(BlueprintPure, Category = "Survivor")
	float GetLieChance() const;

	/** Not home: nobody answers, the actor is hidden (a bridge: out sabotaging...). Not saved. */
	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void SetAway(bool bInAway);

	UFUNCTION(BlueprintPure, Category = "Survivor")
	bool IsAway() const { return bAway; }

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void OpenHideout(AActor* Player);

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void MakeHostile();

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void Detain();

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void Leave();

	UFUNCTION(BlueprintCallable, Category = "Survivor")
	void Kill();

	/** Called by the subsystem after a load. */
	void ApplySavedState();

	/** Publishes on the bus with this survivor as sender and its id as Name. */
	void Publish(const FGameplayTag& EventTag, AActor* Player, const FGameplayTagContainer& Tags = FGameplayTagContainer(), float Magnitude = 0.f) const;

	UPROPERTY(BlueprintAssignable, Category = "Survivor")
	FOnSurvivorLineSpoken OnLineSpoken;

	UPROPERTY(BlueprintAssignable, Category = "Survivor")
	FOnSurvivorStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Survivor")
	FOnSurvivorDealDone OnDealDone;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	/** Prompt for an intercom or door talking to this survivor. */
	FText GetTalkPrompt(bool bThroughDoor) const;

	/** The definition's name, else the id. */
	UFUNCTION(BlueprintPure, Category = "Survivor")
	FText GetDisplayName() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ESurvivorState State = ESurvivorState::Barricaded;
	float Trust = 0.f;
	bool bMet = false;
	bool bDoorOpened = false;
	bool bAway = false;
	TArray<FName> Offered;
	TArray<FName> Completed;
	TArray<FName> EventsSeen;
	double LastTalkTime = -100.0;

	TMap<FGameplayTag, FDelegateHandle> EventHandles;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceAudio;

	const FSurvivorDeal* FindCurrentDeal() const;
	void CompleteDeal(const FSurvivorDeal& Deal, AActor* Player, AActor* Via);
	void SetState(ESurvivorState NewState);
	void ApplyPresence();
	void SetDoorLocked(bool bLocked);
	void SpeakRandom(const TArray<FSurvivorLine>& Lines, AActor* Via);
	void WatchEvents();
	void UnwatchEvents();
	void HandleWatchedEvent(const FEventContext& Context);
	void Save() const;
	void LoadFrom(const FSurvivorSaveEntry& Entry);
};
