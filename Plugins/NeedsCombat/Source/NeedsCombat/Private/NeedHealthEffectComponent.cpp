#include "NeedHealthEffectComponent.h"

#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Actor.h"
#include "NeedComponent.h"
#include "NeedsTags.h"
#include "Time/GameClockSubsystem.h"

UNeedHealthEffectComponent::UNeedHealthEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 1.f;

	FNeedHealthEffect Starving;
	Starving.StageTag = TAG_Need_Hunger_Starving;
	Starving.HealthPerGameHour = -20.f;
	Effects.Add(Starving);
}

void UNeedHealthEffectComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		LastGameTime = Clock->GetGameTimeSeconds();
		Clock->OnTimeRebased.AddDynamic(this, &UNeedHealthEffectComponent::HandleClockRebased);
		Clock->OnTimeJumped.AddDynamic(this, &UNeedHealthEffectComponent::HandleClockJumped);
	}
}

void UNeedHealthEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		Clock->OnTimeRebased.RemoveDynamic(this, &UNeedHealthEffectComponent::HandleClockRebased);
		Clock->OnTimeJumped.RemoveDynamic(this, &UNeedHealthEffectComponent::HandleClockJumped);
	}
	Super::EndPlay(EndPlayReason);
}

void UNeedHealthEffectComponent::HandleClockRebased(double Delta)
{
	// A load is not time lived by the character.
	if (LastGameTime >= 0.0)
	{
		LastGameTime += Delta;
	}
}

void UNeedHealthEffectComponent::HandleClockJumped(double SecondsSkipped)
{
	bTimeJumped = true;
}

void UNeedHealthEffectComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this);
	AActor* Owner = GetOwner();
	if (!Clock || !Owner)
	{
		return;
	}
	const double Now = Clock->GetGameTimeSeconds();
	const double Elapsed = LastGameTime >= 0.0 ? Now - LastGameTime : 0.0;
	LastGameTime = Now;
	const bool bAfterJump = bTimeJumped;
	bTimeJumped = false;
	// Negative: a save was loaded. Very large: a load to a later time; neither is lived time.
	const double HourSeconds = FMath::Max(1.0, Clock->HoursToGameSeconds(1.f));
	if (Elapsed <= 0.0 || Elapsed > HourSeconds * 24.0)
	{
		return;
	}
	const float GameHours = static_cast<float>(Elapsed / HourSeconds);

	TInlineComponentArray<UNeedComponent*> Needs(Owner);
	float Delta = 0.f;
	float Floor = 0.f;
	for (const FNeedHealthEffect& Effect : Effects)
	{
		for (const UNeedComponent* Need : Needs)
		{
			if (Need && Need->IsInStage(Effect.StageTag))
			{
				Delta += Effect.HealthPerGameHour * GameHours;
				Floor = FMath::Max(Floor, Effect.MinHealthPercent);
				break;
			}
		}
	}
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}

	float Current = 0.f;
	float Max = 0.f;
	if (!UHealthLibrary::GetHealth(Owner, Current, Max) || Current <= 0.f)
	{
		return; // no health or already dead
	}
	if (Delta < 0.f)
	{
		if (bAfterJump)
		{
			Floor = FMath::Max(Floor, MinHealthPercentAfterTimeJump);
		}
		const float Lowest = Max * Floor / 100.f;
		Delta = FMath::Max(Delta, Lowest - Current);
		if (Delta >= 0.f)
		{
			return;
		}
	}
	UHealthLibrary::ModifyHealth(Owner, Delta);
}
