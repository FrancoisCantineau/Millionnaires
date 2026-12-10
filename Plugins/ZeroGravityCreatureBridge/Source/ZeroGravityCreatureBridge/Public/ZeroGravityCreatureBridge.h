#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZeroGravityCreatureBridge.generated.h"

struct FEventContext;
class APawn;
class UCreatureBrainComponent;

/**
 * PROJECT GLUE between ZeroGravity and CreatureAI.
 *  - A creature pawn with a Zero Gravity Movement component gets Creature.State.Weightless on its
 *    brain while its area is weightless, and Creature.State.Adrift while it floats (response Float).
 *  - Archetypes decide what that means: block Attack with Adrift for creatures that become prey,
 *    give the Zero-G Lunge behaviour (this plugin) to creatures that cling and hunt better without
 *    gravity. Nothing changes for archetypes that use neither.
 *  - Updated on the Event.Gravity.Body.* events, and re-checked every second for creatures spawned
 *    or possessed after the event.
 * Disable this plugin and creatures float or cling without changing their mind.
 */
UCLASS()
class ZEROGRAVITYCREATUREBRIDGE_API UZeroGravityCreatureBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Sets the state tags of Brain from its pawn's Zero Gravity Movement component. */
	static void SyncBrain(UCreatureBrainComponent* Brain);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleBodyEvent(const FEventContext& Context);
	void SyncAll();

	FDelegateHandle WeightlessHandle;
	FDelegateHandle GroundedHandle;
	FTimerHandle SyncTimer;
};
