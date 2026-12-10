#include "SuitUpgradeExtension.h"

#include "ZeroGravityMovementComponent.h"
#include "GameFramework/Actor.h"

namespace SuitUpgradeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_Thrusters, "Stat.Suit.Thrusters", "Suit has thrusters (>= 0.5).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_ThrusterTank, "Stat.Suit.ThrusterTank", "Seconds of thrust in the suit tank.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_ThrusterPower, "Stat.Suit.ThrusterPower", "Thruster acceleration.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_ThrusterRefill, "Stat.Suit.ThrusterRefill", "Thruster tank refill per second.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_PushOff, "Stat.Suit.PushOff", "Speed of a push-off against a surface.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_Grip, "Stat.Suit.Grip", "Grab braking and reach.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Suit_ImpactTolerance, "Stat.Suit.ImpactTolerance", "Speed from which an impact hurts.");
}

void USuitUpgradeExtension::ApplyUpgrades(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}
	using namespace SuitUpgradeTags;
	TInlineComponentArray<UZeroGravityMovementComponent*> Bodies(Actor);
	for (UZeroGravityMovementComponent* Body : Bodies)
	{
		const float ThrustersBase = GetBaseline(Body, TEXT("bHasThrusters"), Body->bHasThrusters ? 1.f : 0.f);
		Body->bHasThrusters = GetStat(Stat_Suit_Thrusters, ThrustersBase) >= 0.5f;
		Body->ThrusterCapacity = FMath::Max(0.f, GetStat(Stat_Suit_ThrusterTank, GetBaseline(Body, TEXT("ThrusterCapacity"), Body->ThrusterCapacity)));
		Body->ThrusterAcceleration = FMath::Max(0.f, GetStat(Stat_Suit_ThrusterPower, GetBaseline(Body, TEXT("ThrusterAcceleration"), Body->ThrusterAcceleration)));
		Body->ThrusterRefillRate = FMath::Max(0.f, GetStat(Stat_Suit_ThrusterRefill, GetBaseline(Body, TEXT("ThrusterRefillRate"), Body->ThrusterRefillRate)));
		Body->PushOffSpeed = FMath::Max(0.f, GetStat(Stat_Suit_PushOff, GetBaseline(Body, TEXT("PushOffSpeed"), Body->PushOffSpeed)));
		Body->GrabBrakeDeceleration = FMath::Max(0.f, GetStat(Stat_Suit_Grip, GetBaseline(Body, TEXT("GrabBrakeDeceleration"), Body->GrabBrakeDeceleration)));
		Body->SurfaceReach = FMath::Clamp(GetStat(Stat_Suit_Grip, GetBaseline(Body, TEXT("SurfaceReach"), Body->SurfaceReach)), 0.f, 200.f);
		Body->HardImpactSpeed = FMath::Max(100.f, GetStat(Stat_Suit_ImpactTolerance, GetBaseline(Body, TEXT("HardImpactSpeed"), Body->HardImpactSpeed)));
	}
}

void USuitUpgradeExtension::ForgetActor(AActor* Actor)
{
	PruneBaselines();
}
