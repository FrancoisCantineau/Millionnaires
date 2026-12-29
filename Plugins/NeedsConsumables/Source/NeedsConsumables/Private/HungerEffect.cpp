#include "HungerEffect.h"

#include "GameplayTagContainer.h"
#include "HungerComponent.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Consumable_Food, "Consumable.Food");


UHungerEffect::UHungerEffect()
{
	EffectTags.AddTag(TAG_Consumable_Food);
	EffectDescription = NSLOCTEXT("NeedsConsumables", "Hunger", "Restores hunger");
}

bool UHungerEffect::CanApplyEffect_Implementation(const FConsumableContext& Context) const
{
	if (!Super::CanApplyEffect_Implementation(Context))
	{
		return false;
	}

	const UHungerComponent* Hunger = Context.Target->FindComponentByClass<UHungerComponent>();
	return Hunger && !Hunger->IsFull();
}

EConsumableResult UHungerEffect::ApplyEffect_Implementation(const FConsumableContext& Context)
{
	UHungerComponent* Hunger = Context.Target ? Context.Target->FindComponentByClass<UHungerComponent>() : nullptr;
	if (!Hunger)
	{
		return EConsumableResult::Failed_NoTarget;
	}

	if (Hunger->IsFull())
	{
		return EConsumableResult::Failed_AlreadyFull;
	}

	const float Amount = bUsePercentage ? Hunger->GetMaxSatiety() * (HungerAmount / 100.0f) : HungerAmount;
	Hunger->AddSatiety(Amount);
	return EConsumableResult::Success;
}
