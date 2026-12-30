#include "BatteryEffect.h"

#include "FlashlightEquipmentComponent.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Consumable_Battery, "Consumable.Battery");

UBatteryEffect::UBatteryEffect()
{
    EffectTags.AddTag(TAG_Consumable_Battery);
    EffectDescription = NSLOCTEXT("FlashlightConsumables", "Battery", "Recharges flashlight battery");
}

/*
 * Check if the effect can be applied in the given context
 */
bool UBatteryEffect::CanApplyEffect_Implementation(const FConsumableContext& Context) const
{
    if (!Context.Target)
    {
        return false;
    }

    UFlashlightEquipmentComponent* Flashlight = Context.Target->FindComponentByClass<UFlashlightEquipmentComponent>();
    if (!Flashlight)
    {
        return false;
    }

    return Flashlight->GetBatteryPercentage() < 100.0f;
}

/*
 * Apply the battery recharge effect
 */
EConsumableResult UBatteryEffect::ApplyEffect_Implementation(const FConsumableContext& Context)
{
    if (!Context.Target)
    {
        return EConsumableResult::Failed_NoTarget;
    }

    UFlashlightEquipmentComponent* Flashlight = Context.Target->FindComponentByClass<UFlashlightEquipmentComponent>();
    if (!Flashlight)
    {
        return EConsumableResult::Failed_CannotConsume;
    }

    if (Flashlight->GetBatteryPercentage() >= 100.0f)
    {
        return EConsumableResult::Failed_AlreadyFull;
    }

    Flashlight->RechargeBattery(ChargeAmount, bFullRecharge);
    
    return EConsumableResult::Success;
}