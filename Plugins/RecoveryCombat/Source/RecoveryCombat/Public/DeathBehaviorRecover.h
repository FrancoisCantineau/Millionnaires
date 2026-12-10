#pragma once

#include "CoreMinimal.h"
#include "Characters/Death/Behaviors/DeathBehaviorObjectBase.h"
#include "DeathBehaviorRecover.generated.h"

class ARecoveryPoint;

/**
 * Death behaviour for the player: instead of game over, black out and wake up at a recovery point
 * (URecoveryComponent on the owner, from the PlayerRecovery plugin). On waking up the character is
 * revived: death ability cancelled, State.Dead cleared, ragdoll undone, health set to
 * RecoveredHealthPercent. Add it to the player's DeathHandlerComponent behaviours, after DeathRagdoll.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Wake Up (recovery)"))
class RECOVERYCOMBAT_API UDeathBehaviorRecover : public UDeathBehaviorObjectBase
{
	GENERATED_BODY()

public:
	virtual void Execute() override;

	/** Health after waking up, in percent of max health. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float RecoveredHealthPercent = 35.f;

private:
	UFUNCTION()
	void HandleWakingUp(ARecoveryPoint* Point);

	void Revive();
};
