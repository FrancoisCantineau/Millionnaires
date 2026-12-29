#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CreatureTypes.h"
#include "CreatureBrainComponent.generated.h"

class AAIController;
class APawn;
class UCreatureArchetype;
class UCreatureBehavior;
class UCreatureComponent;
class ACreatureTerritoryVolume;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCreatureBehaviorChanged, UCreatureBehavior*, OldBehavior, UCreatureBehavior*, NewBehavior);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCreatureThreatEvent, FGameplayTag, EventTag);

/**
 * The creature's brain, on its AI controller (ACreatureAIController creates it).
 *  - Every think: updates FCreatureKnowledge (where the player is, whether the player sees the
 *    creature, light on both, noises heard), then runs the best-scoring behaviour.
 *  - Gives behaviours their toolbox: move at a speed mode, face, back off while facing, freeze,
 *    shadow step, play sounds, publish threat events, state tags, director tokens.
 *
 * Console: creature.Debug 1 draws every creature's knowledge and running behaviour.
 */
UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class CREATUREAI_API UCreatureBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCreatureBrainComponent();

	UPROPERTY(BlueprintAssignable, Category = "Creature")
	FOnCreatureBehaviorChanged OnBehaviorChanged;

	/** Every threat event this creature publishes (also on the event bus). */
	UPROPERTY(BlueprintAssignable, Category = "Creature")
	FOnCreatureThreatEvent OnThreatEvent;

	/** Starts thinking with Archetype (copies its behaviours). Called by the controller on possess. */
	UFUNCTION(BlueprintCallable, Category = "Creature")
	void StartBrain(UCreatureArchetype* InArchetype);

	UFUNCTION(BlueprintCallable, Category = "Creature")
	void StopBrain();

	UFUNCTION(BlueprintPure, Category = "Creature")
	bool IsRunning() const { return Archetype != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Creature")
	UCreatureArchetype* GetArchetype() const { return Archetype; }

	UFUNCTION(BlueprintPure, Category = "Creature")
	const FCreatureKnowledge& GetKnowledge() const { return Knowledge; }

	UFUNCTION(BlueprintPure, Category = "Creature")
	UCreatureBehavior* GetCurrentBehavior() const { return CurrentBehavior; }

	/** This creature's own copy of a behaviour, by class (first match). */
	UFUNCTION(BlueprintPure, Category = "Creature", meta = (DeterminesOutputType = "BehaviorClass"))
	UCreatureBehavior* FindBehavior(TSubclassOf<UCreatureBehavior> BehaviorClass) const;

	/** Gives this creature a behaviour its archetype does not have (bridges), until its brain stops. Returns the
	 *  one it already has, if any. */
	UFUNCTION(BlueprintCallable, Category = "Creature", meta = (DeterminesOutputType = "BehaviorClass"))
	UCreatureBehavior* FindOrAddBehavior(TSubclassOf<UCreatureBehavior> BehaviorClass);

	UFUNCTION(BlueprintPure, Category = "Creature")
	AAIController* GetAIController() const;

	UFUNCTION(BlueprintPure, Category = "Creature")
	APawn* GetPawn() const;

	UFUNCTION(BlueprintPure, Category = "Creature")
	UCreatureComponent* GetCreatureComponent() const;

	UFUNCTION(BlueprintPure, Category = "Creature")
	ACreatureTerritoryVolume* GetTerritory() const;

	// --- Movement ---

	/** Starts a path move. False if no path could be requested. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	bool MoveToLocation(FVector Location, ECreatureSpeed Speed = ECreatureSpeed::Walk, float AcceptanceRadius = 50.0f);

	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	bool MoveToActor(AActor* Goal, ECreatureSpeed Speed = ECreatureSpeed::Run, float AcceptanceRadius = 80.0f);

	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void StopMoving();

	/** A path move is in progress. */
	UFUNCTION(BlueprintPure, Category = "Creature|Movement")
	bool IsMoving() const;

	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void SetSpeed(ECreatureSpeed Speed);

	/** Keeps facing Location / Goal (through the controller focus). */
	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void FaceLocation(FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void FaceActor(AActor* Goal);

	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void ClearFacing();

	/** On: the creature turns toward its focus instead of its movement, so it can back away while
	 *  staring at the player. Off: back to the pawn's own rotation settings. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void SetFaceFocusWhileMoving(bool bEnable);

	/** Freezes the pawn in its current pose (animation paused, no movement, no turning). */
	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	void SetPoseFrozen(bool bFrozen);

	UFUNCTION(BlueprintPure, Category = "Creature|Movement")
	bool IsPoseFrozen() const { return bPoseFrozen; }

	/** Teleports to Destination (projected on the navmesh) if the target sees neither the creature
	 *  nor the destination and the director grants a shadow-step token. Plays Sounds.ShadowStep at
	 *  the destination and publishes Event.Threat.Moved. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Movement")
	bool TryShadowStep(FVector Destination);

	/** True if the target could see a creature standing at Location (view, walls and light). */
	UFUNCTION(BlueprintCallable, Category = "Creature|Perception")
	bool CouldTargetSeeLocation(FVector Location) const;

	// --- Feedback ---

	/** Plays Sound at the creature (spatialised). */
	UFUNCTION(BlueprintCallable, Category = "Creature|Feedback")
	void PlayCreatureSound(USoundBase* Sound, float VolumeMultiplier = 1.0f);

	/** Publishes EventTag on the gameplay event bus (Sender = creature, Instigator = target,
	 *  archetype tag in AdditionalTags) and fires OnThreatEvent. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Feedback")
	void PublishThreatEvent(FGameplayTag EventTag);

	/** Same, with an explicit event location. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Feedback")
	void PublishThreatEventAt(FGameplayTag EventTag, FVector Location);

	// --- State shared between behaviours ---

	UFUNCTION(BlueprintCallable, Category = "Creature|State")
	void AddStateTag(FGameplayTag Tag) { StateTags.AddTag(Tag); }

	UFUNCTION(BlueprintCallable, Category = "Creature|State")
	void RemoveStateTag(FGameplayTag Tag) { StateTags.RemoveTag(Tag); }

	UFUNCTION(BlueprintPure, Category = "Creature|State")
	bool HasStateTag(FGameplayTag Tag) const { return StateTags.HasTag(Tag); }

	UFUNCTION(BlueprintPure, Category = "Creature|State")
	const FGameplayTagContainer& GetStateTags() const { return StateTags; }

	// --- Director ---

	/** Asks the threat director for a pacing token (Creature.Token.*). Always true without director. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Director")
	bool AcquireToken(FGameplayTag Token);

	UFUNCTION(BlueprintCallable, Category = "Creature|Director")
	void ReleaseToken(FGameplayTag Token);

	/** Called by the controller when hearing perceives a noise. Walls and habit may still silence it. */
	void NotifyNoiseHeard(const FVector& Location, float Loudness, AActor* Source = nullptr, FName Tag = NAME_None);

	/** It searched around Location and found nothing: for a while, noises from there fool it less. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Perception")
	void RememberSearchedPlace(FVector Location);

	/** Something hurt it from Location: whatever its senses, it now knows where to look. */
	UFUNCTION(BlueprintCallable, Category = "Creature|Perception")
	void NotifyAttackedFrom(FVector Location);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Think(float DeltaSinceLastThink);
	void UpdateKnowledge(float DeltaTime);
	void SelectBehavior();
	void SwitchTo(UCreatureBehavior* NewBehavior);
	void RerollMoods();
	APawn* FindTarget() const;
	void SetLastNoise(const FVector& Location, float Loudness);
	bool WasFooledAt(const FVector& Location) const;
	void DrawDebug() const;

	UPROPERTY(Transient)
	TObjectPtr<UCreatureArchetype> Archetype;

	/** This creature's copies of the archetype behaviours. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UCreatureBehavior>> Behaviors;

	UPROPERTY(Transient)
	TObjectPtr<UCreatureBehavior> CurrentBehavior;

	UPROPERTY(Transient)
	FCreatureKnowledge Knowledge;
	FGameplayTagContainer StateTags;
	FGameplayTagContainer HeldTokens;

	float ThinkAccumulator = 0.0f;
	float MoodTimer = 0.0f;
	float TargetLightTimer = 0.0f;
	float CurrentScore = 0.0f;
	FVector LastPerceivedLocation = FVector::ZeroVector;
	bool bHasPerceivedTarget = false;

	struct FSearchedPlace
	{
		FVector Location = FVector::ZeroVector;
		float Time = 0.0f;
	};
	TArray<FSearchedPlace> SearchedPlaces;
	float LastHeardEventTime = -1000.0f;

	bool bPoseFrozen = false;
	float SavedAnimRate = 1.0f;
	bool bFacingFocus = false;
	bool bSavedOrientToMovement = false;
	bool bSavedUseControllerDesiredRotation = false;
};
