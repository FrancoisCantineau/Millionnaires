#include "FlashlightUpgradeExtension.h"

#include "FlashlightEquipmentComponent.h"
#include "GameFramework/Actor.h"

namespace FlashlightUpgradeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Battery, "Stat.Flashlight.Battery", "Flashlight battery capacity.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Drain, "Stat.Flashlight.Drain", "Flashlight battery drain per second.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Brightness, "Stat.Flashlight.Brightness", "Flashlight intensity.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Range, "Stat.Flashlight.Range", "Flashlight attenuation radius.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Beam, "Stat.Flashlight.Beam", "Flashlight cone angles.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_Shielding, "Stat.Flashlight.Shielding", "Flashlight resistance to interference (0..1).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Flashlight_FlickerThreshold, "Stat.Flashlight.FlickerThreshold", "Battery percent under which the flashlight stutters.");
}

void UFlashlightUpgradeExtension::ApplyUpgrades(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}
	using namespace FlashlightUpgradeTags;
	TInlineComponentArray<UFlashlightEquipmentComponent*> Flashlights(Actor);
	for (UFlashlightEquipmentComponent* Light : Flashlights)
	{
		Light->MaxBatteryCharge = FMath::Max(1.f, GetStat(Stat_Flashlight_Battery, GetBaseline(Light, TEXT("MaxBatteryCharge"), Light->MaxBatteryCharge)));
		Light->DrainRate = FMath::Max(0.f, GetStat(Stat_Flashlight_Drain, GetBaseline(Light, TEXT("DrainRate"), Light->DrainRate)));
		Light->MaxIntensity = FMath::Max(0.f, GetStat(Stat_Flashlight_Brightness, GetBaseline(Light, TEXT("MaxIntensity"), Light->MaxIntensity)));
		Light->MinIntensity = FMath::Max(0.f, GetStat(Stat_Flashlight_Brightness, GetBaseline(Light, TEXT("MinIntensity"), Light->MinIntensity)));
		Light->AttenuationRadius = FMath::Max(1.f, GetStat(Stat_Flashlight_Range, GetBaseline(Light, TEXT("AttenuationRadius"), Light->AttenuationRadius)));
		Light->OuterConeAngle = FMath::Clamp(GetStat(Stat_Flashlight_Beam, GetBaseline(Light, TEXT("OuterConeAngle"), Light->OuterConeAngle)), 1.f, 80.f);
		Light->InnerConeAngle = FMath::Clamp(GetStat(Stat_Flashlight_Beam, GetBaseline(Light, TEXT("InnerConeAngle"), Light->InnerConeAngle)), 0.f, Light->OuterConeAngle);
		Light->InterferenceResistance = FMath::Clamp(GetStat(Stat_Flashlight_Shielding, GetBaseline(Light, TEXT("InterferenceResistance"), Light->InterferenceResistance)), 0.f, 0.9f);
		Light->LowBatteryFlickerThreshold = FMath::Clamp(GetStat(Stat_Flashlight_FlickerThreshold, GetBaseline(Light, TEXT("LowBatteryFlickerThreshold"), Light->LowBatteryFlickerThreshold)), 0.f, 100.f);
		Light->ApplyLightSettings();
	}
}

void UFlashlightUpgradeExtension::ForgetActor(AActor* Actor)
{
	PruneBaselines();
}
