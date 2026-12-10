#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "UpgradeExtension.h"
#include "SuitUpgradeExtension.generated.h"

/**
 * Stats of the suit that upgrades can change (FUpgradeStatModifier.Stat), base = the value set on the
 * Zero Gravity Movement component in the character Blueprint:
 *  Stat.Suit.Thrusters         bHasThrusters (base 0 or 1; Add 1 gives thrusters to a suit without)
 *  Stat.Suit.ThrusterTank      ThrusterCapacity (seconds of thrust)
 *  Stat.Suit.ThrusterPower     ThrusterAcceleration
 *  Stat.Suit.ThrusterRefill    ThrusterRefillRate
 *  Stat.Suit.PushOff           PushOffSpeed
 *  Stat.Suit.Grip              GrabBrakeDeceleration and SurfaceReach (stops faster, grabs from further)
 *  Stat.Suit.ImpactTolerance   HardImpactSpeed (higher = hits hurt later)
 */
namespace SuitUpgradeTags
{
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_Thrusters);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_ThrusterTank);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_ThrusterPower);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_ThrusterRefill);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_PushOff);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_Grip);
	ZEROGRAVITYUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Suit_ImpactTolerance);
}

/** Applies the suit upgrades to every UZeroGravityMovementComponent of an upgrade receiver. */
UCLASS()
class ZEROGRAVITYUPGRADESBRIDGE_API USuitUpgradeExtension : public UUpgradeExtension
{
	GENERATED_BODY()

public:
	virtual void ApplyUpgrades(AActor* Actor) override;
	virtual void ForgetActor(AActor* Actor) override;
};
