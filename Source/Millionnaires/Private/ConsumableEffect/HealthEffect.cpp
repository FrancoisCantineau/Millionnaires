#include "ConsumableEffect/HealthEffect.h"
#include "GameplayTagContainer.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Consumable_Health, "Consumable.Health");


UHealthEffect::UHealthEffect()
{
    EffectTags.AddTag(TAG_Consumable_Health);
    EffectDescription = FText::FromString("Restores health");
}

bool UHealthEffect::CanApplyEffect_Implementation(const FConsumableContext& Context) const
{
    if (!Super::CanApplyEffect_Implementation(Context))
    {
        return false;
    }

    float CurrentHealth = 0.f;
    float MaxHealth = 0.f;
    if (!UHealthLibrary::GetHealth(Context.Target, CurrentHealth, MaxHealth))
    {
        return false;
    }

    if (CurrentHealth >= MaxHealth)
    {
        return false;
    }

    return true;
}

EConsumableResult UHealthEffect::ApplyEffect_Implementation(const FConsumableContext& Context)
{
    float CurrentHealth = 0.f;
    float MaxHealth = 0.f;
    if (!UHealthLibrary::GetHealth(Context.Target, CurrentHealth, MaxHealth))
    {
        return EConsumableResult::Failed_NoTarget;
    }

    if (CurrentHealth >= MaxHealth)
    {
        return EConsumableResult::Failed_AlreadyFull;
    }

    float HealAmount = HealthAmount;
    if (bUsePercentage)
    {
        HealAmount = MaxHealth * (HealthAmount / 100.0f);
    }

    UHealthLibrary::ModifyHealth(Context.Target, HealAmount);
    
    return EConsumableResult::Success;
}