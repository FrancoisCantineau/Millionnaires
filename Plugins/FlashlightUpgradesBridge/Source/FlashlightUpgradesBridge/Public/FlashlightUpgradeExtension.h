#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "UpgradeExtension.h"
#include "FlashlightUpgradeExtension.generated.h"

/**
 * Stats of the flashlight that upgrades can change (FUpgradeStatModifier.Stat), base = the value set on the
 * component in the character Blueprint:
 *  Stat.Flashlight.Battery         MaxBatteryCharge (a bigger battery: the charge does not jump, refill it)
 *  Stat.Flashlight.Drain           DrainRate (lower = lasts longer: use Multiply 0.8)
 *  Stat.Flashlight.Brightness      MaxIntensity and MinIntensity (brighter light freezes light-shy creatures
 *                                  harder: LightSense reads the real intensity)
 *  Stat.Flashlight.Range           AttenuationRadius
 *  Stat.Flashlight.Beam            OuterConeAngle and InnerConeAngle
 *  Stat.Flashlight.Shielding       InterferenceResistance (base 0, use Add 0.3), clamped 0..0.9
 *  Stat.Flashlight.FlickerThreshold LowBatteryFlickerThreshold (percent)
 */
namespace FlashlightUpgradeTags
{
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Battery);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Drain);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Brightness);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Range);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Beam);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_Shielding);
	FLASHLIGHTUPGRADESBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Flashlight_FlickerThreshold);
}

/** Applies the flashlight upgrades to every UFlashlightEquipmentComponent of an upgrade receiver. */
UCLASS()
class FLASHLIGHTUPGRADESBRIDGE_API UFlashlightUpgradeExtension : public UUpgradeExtension
{
	GENERATED_BODY()

public:
	virtual void ApplyUpgrades(AActor* Actor) override;
	virtual void ForgetActor(AActor* Actor) override;
};
