#include "SpoiledFoodEffect.h"

#include "GameFramework/Actor.h"
#include "HungerComponent.h"
#include "Time/GameClockSubsystem.h"

USpoiledFoodEffect::USpoiledFoodEffect()
{
	HungerAmount = 10.f;
	EffectDescription = NSLOCTEXT("NeedsConsumables", "SpoiledFood", "Fills a little, then makes sick");
}

EConsumableResult USpoiledFoodEffect::ApplyEffect_Implementation(const FConsumableContext& Context)
{
	const EConsumableResult Result = Super::ApplyEffect_Implementation(Context);
	UHungerComponent* Hunger = Context.Target ? Context.Target->FindComponentByClass<UHungerComponent>() : nullptr;
	UGameClockSubsystem* Clock = UGameClockSubsystem::Get(Context.Target);
	if (Result != EConsumableResult::Success || !Hunger || !Clock || SickHours <= 0.f)
	{
		return Result;
	}
	// One source per meal: two bad meals are twice as bad, and each ends in its own time.
	const FName Source(TEXT("SpoiledFood"), static_cast<int32>(FMath::Rand()) + 1);
	Hunger->SetDecayModifier(Source, SickDecayMultiplier);
	TWeakObjectPtr<UHungerComponent> WeakHunger(Hunger);
	Clock->ScheduleNativeIn(Clock->HoursToGameSeconds(SickHours), Hunger, [WeakHunger, Source]()
	{
		if (UHungerComponent* Sick = WeakHunger.Get())
		{
			Sick->RemoveDecayModifier(Source);
		}
	});
	return Result;
}
