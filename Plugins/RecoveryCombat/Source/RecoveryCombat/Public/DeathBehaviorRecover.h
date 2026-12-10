#pragma once

#include "CoreMinimal.h"
#include "Characters/Death/Behaviors/DeathBehaviorObjectBase.h"
#include "DeathBehaviorRecover.generated.h"

class ARecoveryPoint;

/**
 * Death behaviour for the player, no game over:
 * 1) during an important mission, the player takes over the next crew member (UCrewRelaySubsystem);
 *    this body stays dead in the level, to be looted and carried back to the infirmary;
 * 2) otherwise (or nobody left) black out and wake up at a recovery point (URecoveryComponent on the
 *    owner): the character is revived, death ability cancelled, State.Dead cleared, ragdoll undone,
 *    health set to RecoveredHealthPercent.
 * Add it to the player's DeathHandlerComponent behaviours, after DeathRagdoll.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Crew Relay or Wake Up"))
class RECOVERYCOMBAT_API UDeathBehaviorRecover : public UDeathBehaviorObjectBase
{
	GENERATED_BODY()

public:
	virtual void Execute() override;

	/** Try the crew relay before the wake-up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	bool bTryCrewRelay = true;

	/** Health after waking up, in percent of max health. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float RecoveredHealthPercent = 35.f;

private:
	UFUNCTION()
	void HandleWakingUp(ARecoveryPoint* Point);

	void Revive();
};
