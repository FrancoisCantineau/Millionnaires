#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "CreatureDirectorSubsystem.generated.h"

class APawn;
class UCreatureBrainComponent;
struct FCreatureHeardNoise;
struct FCreatureTargetView;
struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCreatureAggressionChanged, float, NewAggression);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFilterCreatureNoise, const UCreatureBrainComponent& /*Listener*/, FCreatureHeardNoise& /*Noise*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnFilterCreatureTargetView, const UCreatureBrainComponent& /*Creature*/, const APawn& /*Target*/, FCreatureTargetView& /*View*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCreatureBrain, UCreatureBrainComponent& /*Brain*/);

/**
 * The threat director: keeps fear paced instead of constant.
 *  - Aggression (0..1) shared by all creatures: base + mission pressure steps + ambience peak +
 *    Blueprint/bridge boosts (e.g. a power cut in a creature's zone).
 *  - Pacing tokens (Creature.Token.*): only one creature reveals itself at a time and not too
 *    often; only N attack at once; shadow steps are rationed.
 *  - Lull / peak from the ambience (Event.Atmosphere.Lull / Peak): no reveal during a lull.
 *  - The rare signature creature: may be spawned behind the player, in the dark, now and then.
 *
 * Console: creature.Aggression <0..1|-1>, creature.Signature (force a spawn), creature.Debug 1.
 */
UCLASS()
class CREATUREAI_API UCreatureDirectorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCreatureDirectorSubsystem* Get(const UObject* WorldContextObject);

	UPROPERTY(BlueprintAssignable, Category = "Creature Director")
	FOnCreatureAggressionChanged OnAggressionChanged;

	/** A noise reaches a creature: muffle it, or silence it with a loudness of 0. */
	FOnFilterCreatureNoise OnFilterNoise;

	/** Several times a second per creature: how well it can perceive its target. Lower the scales, never raise them. */
	FOnFilterCreatureTargetView OnFilterTargetView;

	/** A creature starts thinking (its behaviours are there, others can be added). */
	FOnCreatureBrain OnBrainStarted;

	//~ UWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	void RegisterBrain(UCreatureBrainComponent* Brain);
	void UnregisterBrain(UCreatureBrainComponent* Brain);

	/** Every running creature brain. */
	TArray<UCreatureBrainComponent*> GetBrains() const;

	/** Current aggression, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Creature Director")
	float GetAggression() const;

	/** Forces the aggression (debug, scripted scenes). Negative = back to the computed value. */
	UFUNCTION(BlueprintCallable, Category = "Creature Director")
	void SetAggressionOverride(float Value);

	/** Adds a named boost (e.g. "PowerCut.Zone.Quarter"); the same key replaces the old value. 0 removes it. */
	UFUNCTION(BlueprintCallable, Category = "Creature Director")
	void SetAggressionBoost(FName Key, float Amount);

	/** Mission pressure steps received so far. */
	UFUNCTION(BlueprintPure, Category = "Creature Director")
	int32 GetPressureSteps() const { return PressureSteps; }

	UFUNCTION(BlueprintCallable, Category = "Creature Director")
	void AddPressureStep();

	UFUNCTION(BlueprintCallable, Category = "Creature Director")
	void ResetPressure();

	UFUNCTION(BlueprintPure, Category = "Creature Director")
	bool IsInLull() const { return bLull; }

	UFUNCTION(BlueprintPure, Category = "Creature Director")
	bool IsInPeak() const { return bPeak; }

	/** Grants Token (Creature.Token.*) to Holder if pacing allows it. Holding twice is fine. */
	bool TryAcquireToken(FGameplayTag Token, const UObject* Holder);

	void ReleaseToken(FGameplayTag Token, const UObject* Holder);

	/** Releases every token of Holder (creature removed). */
	void ReleaseAllTokens(const UObject* Holder);

	/** Seconds before anyone may reveal again (0 = now). */
	UFUNCTION(BlueprintPure, Category = "Creature Director")
	float GetRevealCooldownRemaining() const;

	/** Spawns the signature creature now (behind the player, in the dark). */
	UFUNCTION(BlueprintCallable, Category = "Creature Director")
	APawn* SpawnSignatureCreature();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void BindEventBus();
	void UnbindEventBus();
	void HandleBusEvent(const FEventContext& Context);
	void CheckSignature();
	void UpdateSignature();
	void BroadcastAggression();

	TArray<TWeakObjectPtr<UCreatureBrainComponent>> Brains;
	TMap<FGameplayTag, TArray<TWeakObjectPtr<const UObject>>> Tokens;
	TMap<FName, float> Boosts;

	int32 PressureSteps = 0;
	float AggressionOverride = -1.0f;
	bool bLull = false;
	bool bPeak = false;
	float LastRevealTime = -1000.0f;
	float LastShadowStepTime = -1000.0f;
	float LastSignatureTime = -1000.0f;
	float LastBroadcastAggression = -1.0f;

	TWeakObjectPtr<APawn> SignatureCreature;
	float SignatureSpawnTime = 0.0f;

	FTimerHandle SignatureTimer;
	FTimerHandle SignatureLifeTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
};
