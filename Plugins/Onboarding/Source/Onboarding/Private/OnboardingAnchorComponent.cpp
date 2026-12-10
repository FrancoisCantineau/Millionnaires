#include "OnboardingAnchorComponent.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "OnboardingSubsystem.h"
#include "TimerManager.h"

UOnboardingAnchorComponent::UOnboardingAnchorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UOnboardingAnchorComponent::BeginPlay()
{
	Super::BeginPlay();
	SetTaggedVisible(false);
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->RegisterAnchor(this);
	}
}

void UOnboardingAnchorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BlinkTimer);
	}
	if (UOnboardingSubsystem* Onboarding = UOnboardingSubsystem::Get(this))
	{
		Onboarding->UnregisterAnchor(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UOnboardingAnchorComponent::SetHighlighted(bool bOn)
{
	if (bHighlighted == bOn)
	{
		return;
	}
	bHighlighted = bOn;
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(BlinkTimer);
	}
	bBlinkOn = bOn;
	SetTaggedVisible(bOn);
	if (bOn && BlinkPeriod > 0.f && World)
	{
		World->GetTimerManager().SetTimer(BlinkTimer, this, &UOnboardingAnchorComponent::Blink, BlinkPeriod * 0.5f, /*bLoop*/ true);
	}
	OnHighlightChanged.Broadcast(bOn);
}

void UOnboardingAnchorComponent::Blink()
{
	bBlinkOn = !bBlinkOn;
	SetTaggedVisible(bBlinkOn);
}

void UOnboardingAnchorComponent::SetTaggedVisible(bool bVisible)
{
	const AActor* Owner = GetOwner();
	if (!Owner || HighlightComponentTag.IsNone())
	{
		return;
	}
	TInlineComponentArray<USceneComponent*> Components(Owner);
	for (USceneComponent* Component : Components)
	{
		if (Component && Component->ComponentHasTag(HighlightComponentTag))
		{
			Component->SetVisibility(bVisible);
		}
	}
}
