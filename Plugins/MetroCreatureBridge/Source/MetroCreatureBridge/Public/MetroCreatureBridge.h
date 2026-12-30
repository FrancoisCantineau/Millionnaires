#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "MetroCreatureBridge.generated.h"

class ACreatureTerritoryVolume;
class UCreatureBrainComponent;
struct FEventContext;

/**
 * PROJECT GLUE between Metro and CreatureAI: the tunnels are creature territory.
 * Every train stopped dead between two stations (broken down, power cut) inside a creature
 * territory (ACreatureTerritoryVolume, with a margin):
 *  - wakes the creatures of that territory (Creature.State.Awakened: they sense from further);
 *  - makes the lights around the train sputter once (Event.Threat.Disturb at the train);
 *  - raises the director's aggression (+AggressionPerStoppedTrain each, up to MaxBoost).
 * Everything goes back when the train leaves. The screech of the emergency brake and the banging
 * of a repair are heard by the AI on their own (Metro reports them as noises).
 */
UCLASS()
class METROCREATUREBRIDGE_API UMetroCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	float AggressionPerStoppedTrain = 0.15f;
	float MaxBoost = 0.3f;
	/** cm around a territory's box that still counts as inside (tunnels are narrow). */
	float TerritoryMargin = 600.f;
	/** Seconds between two checks (incidents may wake / calm creatures in between). */
	float CheckInterval = 2.f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleTrainEvent(const FEventContext& Context);
	void Refresh();

	FTimerHandle CheckTimer;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
	/** Brains we woke (that were not awake already): calmed when the train leaves. */
	TSet<TWeakObjectPtr<UCreatureBrainComponent>> WokenBrains;
	/** Trains already disturbed during their current stop. */
	TSet<TWeakObjectPtr<AActor>> DisturbedTrains;
};
