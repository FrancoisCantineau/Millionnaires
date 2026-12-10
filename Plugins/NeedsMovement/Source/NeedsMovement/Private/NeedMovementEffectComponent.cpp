#include "NeedMovementEffectComponent.h"

#include "GameFramework/Actor.h"
#include "NativeGameplayTags.h"
#include "NeedComponent.h"
#include "NeedsTags.h"
#include "SpeedProfileComponent.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Status_Weak, "Status.Weak");

namespace NeedsMovementPrivate
{
	const FName SprintSource(TEXT("Sprint"));
}

UNeedMovementEffectComponent::UNeedMovementEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;

	FNeedSpeedEffect Famished;
	Famished.StageTag = TAG_Need_Hunger_Famished;
	Famished.SpeedModifierTag = TAG_Status_Weak;
	SpeedEffects.Add(Famished);

	FNeedSpeedEffect Starving;
	Starving.StageTag = TAG_Need_Hunger_Starving;
	Starving.SpeedModifierTag = TAG_Status_Weak;
	SpeedEffects.Add(Starving);
}

void UNeedMovementEffectComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		TInlineComponentArray<UNeedComponent*> Needs(Owner);
		for (UNeedComponent* Need : Needs)
		{
			Need->OnStageChanged.AddDynamic(this, &UNeedMovementEffectComponent::HandleStageChanged);
		}
	}
	RefreshSpeedModifiers();
}

void UNeedMovementEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		TInlineComponentArray<UNeedComponent*> Needs(Owner);
		for (UNeedComponent* Need : Needs)
		{
			Need->OnStageChanged.RemoveDynamic(this, &UNeedMovementEffectComponent::HandleStageChanged);
			Need->RemoveDecayModifier(NeedsMovementPrivate::SprintSource);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UNeedMovementEffectComponent::HandleStageChanged(FGameplayTag NewStage, FGameplayTag OldStage)
{
	RefreshSpeedModifiers();
}

void UNeedMovementEffectComponent::RefreshSpeedModifiers()
{
	AActor* Owner = GetOwner();
	USpeedProfileComponent* Speed = Owner ? Owner->FindComponentByClass<USpeedProfileComponent>() : nullptr;
	if (!Speed)
	{
		return;
	}

	TSet<FGameplayTag> Wanted;
	TInlineComponentArray<UNeedComponent*> Needs(Owner);
	for (const FNeedSpeedEffect& Effect : SpeedEffects)
	{
		if (!Effect.SpeedModifierTag.IsValid())
		{
			continue;
		}
		for (const UNeedComponent* Need : Needs)
		{
			if (Need->IsInStage(Effect.StageTag))
			{
				Wanted.Add(Effect.SpeedModifierTag);
				break;
			}
		}
	}

	for (const FGameplayTag& Tag : AppliedModifiers.Difference(Wanted))
	{
		Speed->RemoveSpeedModifier(Tag);
	}
	for (const FGameplayTag& Tag : Wanted.Difference(AppliedModifiers))
	{
		Speed->AddSpeedModifier(Tag);
	}
	AppliedModifiers = MoveTemp(Wanted);
}

void UNeedMovementEffectComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	const USpeedProfileComponent* Speed = Owner ? Owner->FindComponentByClass<USpeedProfileComponent>() : nullptr;
	const bool bSprinting = Speed && Speed->IsSprinting();
	if (bSprinting == bSprintModifierApplied)
	{
		return;
	}
	bSprintModifierApplied = bSprinting;

	TInlineComponentArray<UNeedComponent*> Needs(Owner);
	for (UNeedComponent* Need : Needs)
	{
		if (bSprinting)
		{
			Need->SetDecayModifier(NeedsMovementPrivate::SprintSource, SprintDecayMultiplier);
		}
		else
		{
			Need->RemoveDecayModifier(NeedsMovementPrivate::SprintSource);
		}
	}
}
